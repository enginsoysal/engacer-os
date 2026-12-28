"""Run from X20 source root using Python 3, clang and lld-link on x64.
Build two real i386 fixtures. Do not execute their entry points. Use M14's
in-memory file/page adapter with the real parser, mapper and page protection
code. Compare the entire mapped image against a separate Python reader.
"""
from pathlib import Path
from tempfile import TemporaryDirectory
from hashlib import sha256
from struct import unpack_from, pack_into
import subprocess as sp

BASE = 0x41000000
parser = Path("include/engine/winpe32_1410.h")
mapper = Path("kernel/windows8/pe32_1410.inc")
adapter = Path("tests/m14/pe32_1410_host.c").read_text().split('#include "../../kernel')[0]
runner = adapter + r"""
#include "pe32_1410.inc"
int main(int argc, char **argv){
 if(argc!=3)return 90;
 FILE *f=fopen(argv[1],"rb");
 if(!f)return 91;
 image_file.size=fread(file_bytes,1,sizeof(file_bytes),f);
 if(ferror(f)||!feof(f)||fclose(f))return 92;
 image_file.kind=1;
 win_pe32_image1410 im;
 if(!pe32_parse_file1410("fixture",&im))return 10;
 if(pe32_map1410("fixture",&im))return 11;
 if(pe32_protect1410(W8_PE32_IMAGE1410,&im))return 12;
 f=fopen(argv[2],"wb");
 if(!f)return 93;
 if(fwrite(arena,1,im.bytes,f)!=im.bytes)return 94;
 for(unsigned i=0;i<im.bytes/4096;i++){
  if(fputc((int)((entries[i]&7)|((entries[i]&NX)?128:0)),f)==EOF)return 95;
 }
 return fclose(f)?96:0;
}
"""

def read32(buf, pos):
    return unpack_from("<I", buf, pos)[0]

def edit(buf, at, value, fmt="<I"):
    result = bytearray(buf)
    pack_into(fmt, result, at, value)
    return bytes(result)

def fixture(d, base, count):
    src = d/"probe.c"
    src.write_text(
        "static volatile unsigned values[]={" + ",".join(str(91+i*i) for i in range(count)) + "};\n"
        "static volatile unsigned *volatile refs[]={" + ",".join("&values[%d]"%i for i in range(count)) + "};\n"
        "static volatile unsigned tail[1100];\n"
        "unsigned entry(void){return *refs[tail[75]%" + str(count) + "];}\n")
    sp.run(["clang","--target=i386-pc-windows-msvc","-O2","-ffreestanding","-c","probe.c","-o","probe.obj"],cwd=d,check=True)
    sp.run(["lld-link","/machine:x86","/entry:entry","/nodefaultlib","/subsystem:console","/dynamicbase",
            "/fixed:no","/safeseh:no","/base:"+hex(base),"/timestamp:0","/out:probe.exe","probe.obj"],cwd=d,check=True)
    return (d/"probe.exe").read_bytes()

def cases(buf, preferred):
    pe = read32(buf,60)
    opt = pe+24
    n, size = unpack_from("<H12xH",buf,pe+6)
    table = opt+size
    size_image, headers = unpack_from("<II",buf,opt+56)
    if read32(buf,opt+28)!=preferred or preferred==BASE or BASE+size_image>1<<32:
        raise ValueError("invalid test layout")
    image = bytearray(size_image)
    image[:headers] = buf[:headers]
    perms = bytearray([133])*(size_image//4096)
    reloc, total = unpack_from("<II",buf,opt+136)
    raw_reloc = None
    for i in range(n):
        pos = table+40*i
        virtual, rva, length, raw = unpack_from("<IIII",buf,pos+8)
        image[rva:rva+length] = buf[raw:raw+length]
        flags = read32(buf,pos+36)
        rights = 5 if flags & (1<<29) else 135 if flags & (1<<31) else 133
        for page in range(rva,rva+max(virtual,length),4096):
            perms[page//4096] = rights
        if rva<=reloc<rva+length:
            raw_reloc = raw+reloc-rva
    fixes = []
    at = reloc
    while at<reloc+total:
        page, block = unpack_from("<II",image,at)
        if block<8 or block%2 or at+block>reloc+total:
            raise ValueError("bad fixture block")
        for off in range(at+8,at+block,2):
            word = unpack_from("<H",image,off)[0]
            if word>>12==0:
                continue
            if word>>12!=3:
                raise ValueError("unexpected fixture relocation type")
            target = page+(word&4095)
            before = read32(image,target)
            after = BASE+(before-preferred)
            if not BASE<=after<BASE+size_image:
                raise ValueError("reference outside image")
            pack_into("<I",image,target,after)
            fixes.append((target,before,after))
        at += block
    if len(fixes)<2 or raw_reloc is None or not {5,133,135}.issubset(perms):
        raise ValueError("insufficient coverage")
    print("image",sha256(buf).hexdigest(),"base",hex(preferred),"to",hex(BASE),
          "HIGHLOW",len(fixes),"sample",tuple(map(hex,fixes[0])),"mapped",sha256(image).hexdigest())
    yield "mapped",buf,0,bytes(image+perms)
    yield "truncated DOS",buf[:63],10,None
    yield "truncated section table",buf[:table+40*n-1],10,None
    yield "truncated data",buf[:-1],10,None
    yield "bad machine",edit(buf,pe+4,0x8664,"<H"),10,None
    yield "raw overlap",edit(buf,table+40+20,read32(buf,table+20)),10,None
    yield "virtual overlap",edit(buf,table+40+12,read32(buf,table+12)),10,None
    yield "writable code",edit(buf,table+36,read32(buf,table+36)|0x80000000),10,None
    delay=opt+96+13*8
    first=read32(buf,table+12)
    yield "partial delay descriptor",edit(edit(buf,delay,first),delay+4,33),10,None
    yield "unmapped delay directory",edit(edit(buf,delay,size_image),delay+4,64),10,None
    yield "data entry",edit(buf,opt+16,read32(buf,table+40+12)),10,None
    yield "missing fixups",edit(buf,opt+136,0,"<Q"),11,None
    yield "odd block",edit(buf,raw_reloc+4,9),11,None
    yield "bad relocation type",edit(buf,raw_reloc+8,0x6000,"<H"),11,None
    yield "unaligned page",edit(buf,raw_reloc,read32(buf,raw_reloc)+1),11,None
    yield "self relocation",edit(edit(buf,raw_reloc,reloc),raw_reloc+8,0x3000,"<H"),11,None

mutants = [
    (parser,"partial delay descriptor","bytes<32u||bytes%32u","bytes<32u"),
    (parser,"bad machine","win_pe32_u161410(coff+4)!=0x014c","0"),
    (parser,"raw overlap","prior->bytes&&target->raw","0&&prior->bytes&&target->raw"),
    (parser,"virtual overlap","target->rva<previous","((void)previous,0)"),
    (parser,"writable code","(target->flags&0xa0000000u)==0xa0000000u","0"),
    (mapper,"mapped","value+=delta;","value+=delta+1;"),
    (mapper,"mapped","0x80000000u?NX|2:", "0x80000000u?NX:"),
    (mapper,"missing fixups","if(!directory.bytes)return 1;","if(!directory.bytes)return 0;"),
    (mapper,"bad relocation type","type!=3||",""),
    (mapper,"self relocation","if(rva<directory.rva+directory.bytes","if(0&&rva<directory.rva+directory.bytes"),
]
with TemporaryDirectory() as tmp:
    d = Path(tmp)
    (d/"engine").mkdir()
    (d/"runner.c").write_text(runner)
    native = d/"runner.exe"
    originals = {p:p.read_text() for p in (parser,mapper)}
    for p in originals:
        print(p.name,sha256(p.read_bytes()).hexdigest())
    inputs = [list(cases(fixture(d,b,n),b)) for b,n in [(0x600000,7),(0x53000000,635)]]
    for index,(path,tag,old,new) in enumerate([(None,None,None,None)]+mutants):
        native = d/f"runner{index}.exe"
        current = originals.copy()
        if path:
            if current[path].count(old)!=1:
                raise RuntimeError("mutation not unique: "+old)
            current[path] = current[path].replace(old,new)
        (d/"engine"/parser.name).write_text(current[parser])
        (d/mapper.name).write_text(current[mapper])
        sp.run(["clang","-Wall","-Wextra","-Werror","-D_CRT_SECURE_NO_WARNINGS","-I",str(d),"-I","include",
                str(d/"runner.c"),"-o",str(native)],check=True)
        for group in inputs:
            for label,buf,status,want in group:
                if tag and tag!=label:
                    continue
                (d/"input").write_bytes(buf)
                (d/"result").unlink(missing_ok=True)
                rc=sp.run([str(native),"input","result"],cwd=d).returncode
                got = (d/"result").read_bytes() if (d/"result").exists() else None
                if not tag:
                    if (rc,got)!=(status,want):
                        raise RuntimeError((label,rc,status,got==want))
                elif rc!=0 or got is None or got==want:
                    raise RuntimeError(("mutant did not cause intended mismatch",old,label,rc))
        if tag:
            print("detected",index,tag,old)
        else:
            print("two images matched in full, including page permissions")
            for label,_,rc,_ in inputs[0][1:]:
                print("both rejected at", "parser" if rc==10 else "mapper", label)
print("File and page operations simulated. No guest or entry point executed here.")
