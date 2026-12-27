"""Isolated PE32 feasibility trial. Only controlled, vendor-verified inputs.
Install pefile. Pass the pinned libx86emu checkout and an i386 executable."""
from pathlib import Path
import tempfile,subprocess as sp,sys,hashlib,struct,json,shutil
import pefile
w=Path(__file__).resolve().parent
def compile_probe(src,d):
    pin='ce81129c57fdfbf690bebc210a8db97d926cc5e7'
    if sp.check_output(['git','rev-parse','HEAD'],cwd=src,text=True).strip()!=pin: raise ValueError('revision')
    sp.run(['git','diff','--exit-code','HEAD','--','include','*.c'],cwd=src,check=True)
    shutil.copytree(src/'include',d/'include')
    for f in src.glob('*.c'):shutil.copyfile(f,d/f.name)
    for name in ['include/x86emu_int.h','mem.c']:
        p=d/name;s=p.read_text()
        old='#if defined(__i386__) || defined (__x86_64__)'
        if s.count(old)!=1: raise ValueError(name)
        p.write_text(s.replace(old,'#if 0 /* disable native IO and timestamps */'))
    cmd=['clang','-D_CRT_SECURE_NO_WARNINGS','-O2','-I.',w/'probe.c',*sorted(d.glob('*.c')),'-o',d/'probe.exe']
    sp.run(cmd,cwd=d,check=True)
def load(p):
    data=p.read_bytes()
    pe=pefile.PE(data=data,fast_load=True)
    h=pe.OPTIONAL_HEADER
    size=h.SizeOfImage;base=h.ImageBase
    if pe.FILE_HEADER.Machine!=332 or h.Magic!=267 or size>32*1024**2 or size%4096 or not 0<h.SizeOfHeaders<=min(size,len(data)):raise ValueError('image')
    image=bytearray(size);rights=bytearray(size//4096)
    image[:h.SizeOfHeaders]=data[:h.SizeOfHeaders]
    for i in range((h.SizeOfHeaders+4095)//4096):rights[i]=4
    for s in pe.sections:
        pos=s.VirtualAddress;n=s.SizeOfRawData;start=s.PointerToRawData
        end=pos+max(n,s.Misc_VirtualSize)
        if pos%4096 or end>size or start+n>len(data):raise ValueError('section')
        for i in range(pos//4096,(end+4095)//4096):
            if rights[i]:raise ValueError('overlap')
            rights[i]=(s.Characteristics>>29 & 1)|((s.Characteristics>>31&1)<<1)|((s.Characteristics>>30&1)<<2)
        image[pos:pos+n]=data[start:start+n]
    pe.parse_data_directories(directories=[1])
    names=[]
    for dll in pe.DIRECTORY_ENTRY_IMPORT:
        for i in dll.imports:
            off=i.address-base
            if off<0 or off+4>size:raise ValueError('iat')
            struct.pack_into('<I',image,off,0x70000000+16*len(names))
            names.append(dll.dll.decode()+'!'+(i.name.decode() if i.name else '#'+str(i.ordinal)))
    return struct.pack('<IIII',base,size,h.AddressOfEntryPoint,len(names))+image+rights,names
def trial(exe,payload,names):
    r=sp.run([exe],input=payload,capture_output=True,timeout=25,check=True)
    reason,idx,result,steps,reads,writes=map(int,r.stdout.split())
    return dict(stop=reason,first_import=names[idx] if reason==1 else None,engine=result,steps=steps,reads=reads,writes=writes)
if __name__=='__main__':
    src,p=map(lambda a:Path(a).resolve(),sys.argv[1:])
    with tempfile.TemporaryDirectory() as tmp:
        d=Path(tmp);compile_probe(src,d)
        payload,names=load(p)
        print(json.dumps(dict(sha256=hashlib.sha256(p.read_bytes()).hexdigest(),observation=trial(d/'probe.exe',payload,names))))

