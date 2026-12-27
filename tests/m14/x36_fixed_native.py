"""Run in source root with clang/lld-link. Host page simulation, no guest execution."""
from pathlib import Path
from tempfile import TemporaryDirectory
import subprocess as sp

proc = Path("kernel/windows8/process.c").read_text()
bounds = proc[proc.index("static unsigned user_range8(uint64_t address,uint64_t bytes){"):]
bounds = bounds[:bounds.index("\n}")+2]
adapter = Path("tests/m14/pe32_1410_host.c").read_text().split('#include "../../kernel')[0]
adapter = adapter.replace("0x41000000u", "slot")
src = "static unsigned slot;\n" + adapter + """
#include "pe32_1410.inc"
typedef struct {unsigned compat_x86,compat_image36,compat_size36;} private_space142;
static private_space142 a,b,*spaces142[]={&a,&b};
static unsigned active_space142;
""" + bounds + r"""
#define CHECK(x) do{if(!(x)){puts(#x);return 1;}}while(0)
int main(int argc,char **argv){
 CHECK(argc==2);
 FILE *f=fopen(argv[1],"rb");CHECK(f);
 image_file.size=fread(file_bytes,1,sizeof(file_bytes),f);
 CHECK(!ferror(f)&&feof(f)&&!fclose(f));image_file.kind=1;
 win_pe32_image1410 im;
 CHECK(pe32_parse_file1410("fixture",&im));
 CHECK(!im.directories[5].bytes&&im.preferred==0x400000);
 slot=pe32_base36(&im);
#ifdef ENGINE_SETUP_MEDIA75
 CHECK(slot==0x41000000&&pe32_map1410("fixture",&im));
 CHECK(!user_range8(0x400000,1));
#else
 CHECK(slot==0x400000);
 CHECK(!pe32_map1410("fixture",&im));
 CHECK(!pe32_protect1410(slot,&im));
 CHECK(!(entries[im.entry/4096]&(NX|2)));
 for(unsigned i=0;i<im.bytes/4096;i++)CHECK(!(entries[i]&2)||(entries[i]&NX));
 a.compat_x86=b.compat_x86=1;
 a.compat_image36=slot;a.compat_size36=im.bytes;
 CHECK(user_range8(slot,im.bytes)&&user_range8(slot+im.bytes-1,1));
 CHECK(!user_range8(slot+im.bytes-1,2)&&!user_range8(slot+im.bytes,1));
 CHECK(!user_range8(slot,UINT64_MAX));
 active_space142=1;
 CHECK(!user_range8(slot,1));
 b.compat_image36=slot+4096;b.compat_size36=4096;
 CHECK(!user_range8(slot,1)&&user_range8(slot+4096,1));
 im.directories[5].bytes=12;CHECK(pe32_base36(&im)==0x41000000);
 im.directories[5].bytes=0;
 im.preferred=0x57f000;im.bytes=8192;CHECK(pe32_base36(&im)==0x41000000);
 im.preferred=0x3ff000;CHECK(pe32_base36(&im)==0x41000000);
 im.preferred=0x400000;im.bytes=UINT32_MAX;CHECK(pe32_base36(&im)==0x41000000);
#endif
 return 0;
}
"""
mapper = Path("kernel/windows8/pe32_1410.inc").read_text()
with TemporaryDirectory() as tmp:
    d = Path(tmp)
    (d/"fixed.c").write_text("volatile unsigned word=29;unsigned entry(void){return word;}")
    sp.run(["clang","--target=i386-pc-windows-msvc","-c","fixed.c","-o","fixed.obj"],cwd=d,check=True)
    sp.run(["lld-link","/fixed","/base:0x400000","/entry:entry","/subsystem:console","/nodefaultlib","/timestamp:0","fixed.obj"],cwd=d,check=True)
    for idx,(name,old,new) in enumerate([
        ("installed","",""),("setup","",""),
        ("wrong slot","return image->preferred;","return W8_PE32_IMAGE1410;"),
        ("ignore relocation","!image->directories[5].bytes&&",""),
        ("cross boundary","w8_fixed_pe_range1412(image->preferred,image->bytes)","w8_fixed_pe_range1412(image->preferred,1)"),
        ("excess access","bytes<=space->compat_size36-delta","1"),
        ("wrong owner","spaces142[active_space142]","spaces142[0]")]):
        code=src.replace('#include "pe32_1410.inc"', mapper)
        if old:
            if code.count(old)!=1:
                raise RuntimeError(old)
            code=code.replace(old,new)
        (d/"trial.c").write_text(code)
        flags=["-DENGINE_SETUP_MEDIA75"] if name=="setup" else []
        sp.run(["clang","-DENGINE_M14","-D_CRT_SECURE_NO_WARNINGS",*flags,"-Iinclude",str(d/"trial.c"),"-o",str(d/f"test{idx}.exe")],check=True)
        result=sp.run([str(d/f"test{idx}.exe"),str(d/"fixed.exe")],capture_output=True,text=True)
        if result.returncode!=int(bool(old)):
            raise RuntimeError((name,result))
        print(name,"detected" if old else "passed",result.stdout.strip())
