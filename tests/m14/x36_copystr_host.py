"""Compile the production adapter against simulated user memory."""
import hashlib
from pathlib import Path
import subprocess
import tempfile

path = Path(__file__).resolve().parents[2] / "kernel/windows8/pe32_strings36.inc"
print("pe32_strings36.inc",hashlib.sha256(path.read_bytes()).hexdigest())
path2 = path.with_name("pe32_wide36.inc")
print(path2.name,hashlib.sha256(path2.read_bytes()).hexdigest())
path3 = path.with_name("pe32_copystr36.inc")
print(path3.name,hashlib.sha256(path3.read_bytes()).hexdigest())
src = path.read_text()+path2.read_text()+path3.read_text()
prefix = """
#include <stdint.h>
#include <string.h>
enum {X86_STRLEN36,X86_CRT_STRCMP36,X86_STRNCMP36,X86_STRCHR36,X86_STRRCHR36,X86_STRSTR36,X86_CRT_WCSLEN36,X86_CRT_WCSCMP36,X86_CRT_WCSSTR36,X86_CRT_STRCPY36,X86_CRT_STRNCPY36,X86_CRT_STRCAT36,X86_CRT_WCSCPY36,X86_CRT_WCSNCPY36,X86_CRT_WCSCAT36};
static uint8_t ram[16384],reference[16384];
static unsigned fault;
static void finish8(unsigned code){fault=code;}
static int user_access142(uint64_t a,unsigned n,unsigned access){
 return a>=1 && a<sizeof(ram)&&n<=sizeof(ram)-a&&(access==1||a>=4);
}
static int user8(uint64_t a,void *b,unsigned n,unsigned write){
 if(!user_access142(a,n,write?2:1))return 1;
 if(write)memcpy(ram+a,b,n);else memcpy(b,ram+a,n);
 return 0;
}
"""
checks = """
#include <wchar.h>
_Static_assert(sizeof(wchar_t)==2,"Windows host only");
int main(void){
 for(unsigned n=0;n<1024;++n)for(unsigned w=1;w<=2;++w)for(unsigned op=0;op<3;++op){
  unsigned dst=4090,src=12286,limit=(n*31)%1200;
  memset(ram,0xaf,sizeof(ram));
  for(unsigned j=0;j<n*w;++j)ram[src+j]=1+j%255;
  memset(ram+src+n*w,0,w);
  memset(ram+dst+7*w,0,w);
  memcpy(reference,ram,sizeof(ram));
  unsigned count=op==1?limit:n+1;
  for(unsigned i=0;i<count*w;++i)reference[dst+(op==2?7*w:0)+i]=i<n*w?ram[src+i]:0;
  if(pe32_copystr36(X86_CRT_STRCPY36+3*(w-1)+op,(uint32_t[]){dst,src,limit})!=dst)return 1;
  if(fault||memcmp(reference,ram,sizeof(ram)))return 2+op;
 }
 return 0;
}
"""
with tempfile.TemporaryDirectory() as tmp:
    for old,new,expected in [("","",0),("return args[0];","return 0;",1),
                             ("--left;","left=0;",2),("padding=1;","left=0;",3),
                             ("if(!v)break;","if(v)break;",4)]:
        p = Path(tmp)/"trial.c"
        code = path3.read_text()
        p.write_text(prefix+src[:-len(code)]+code.replace(old,new,1)+checks)
        exe = p.with_suffix(".exe")
        subprocess.run(["clang","-O2","-std=c11","-Werror",p,"-o",exe],check=True)
        status = subprocess.run([exe],timeout=30).returncode
        if status != expected:
            raise RuntimeError((old,status))
        print("detected" if old else "matched 6144 guarded buffers",old,status)
print("Hosted RAM only. No guest or real page tables.")
