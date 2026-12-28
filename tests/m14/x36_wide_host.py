"""Compile the production adapter against simulated user memory."""
import hashlib
from pathlib import Path
import subprocess
import tempfile

path = Path(__file__).resolve().parents[2] / "kernel/windows8/pe32_strings36.inc"
print("pe32_strings36.inc",hashlib.sha256(path.read_bytes()).hexdigest())
path2 = path.with_name("pe32_wide36.inc")
print(path2.name,hashlib.sha256(path2.read_bytes()).hexdigest())
src = path.read_text()+path2.read_text()
prefix = """
#include <stdint.h>
#include <string.h>
enum {X86_STRLEN36,X86_CRT_STRCMP36,X86_STRNCMP36,X86_STRCHR36,X86_STRRCHR36,X86_STRSTR36,X86_CRT_WCSLEN36,X86_CRT_WCSCMP36,X86_CRT_WCSSTR36};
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
static unsigned offset(wchar_t *s){return s?(unsigned)((uint8_t*)s-ram):0;}
static int sign(int x){return (x>0)-(x<0);}
#define CALL(api,x,y) pe32_wide36(api,(uint32_t[]){x,y})
int main(void){
 uint32_t seed=207531;
 for(unsigned i=0;i<4096;++i){
  unsigned n=i%800,m=i%47;
  wchar_t *a=(wchar_t*)(ram+8190-2*n),*b=(wchar_t*)(ram+16382-2*m);
  const wchar_t units[]={0xd800,0xdc01,0x100,0x41};
  for(unsigned j=0;j<n;++j){seed=seed*1664525u+1013904223u;a[j]=units[seed>>30];}
  for(unsigned j=0;j<m;++j){seed=seed*1664525u+1013904223u;b[j]=units[seed>>30];}
  a[n]=0;b[m]=0;
  if(i%2&&n>=m)memcpy(a+n-m,b,m*2);
  unsigned x=offset(a),y=offset(b);
  if(CALL(X86_CRT_WCSLEN36,x,0)!=n)return 1;
  if(CALL(X86_CRT_WCSSTR36,x,y)!=offset(wcsstr(a,b)))return 4;
  if(sign((int)CALL(X86_CRT_WCSCMP36,x,y))!=sign(wcscmp(a,b)))return 5;
 }
 if(fault)return 7;
 ram[16383]=1;CALL(X86_CRT_WCSLEN36,16383,0);
 return fault==0xc0000005u?0:8;
}
"""
with tempfile.TemporaryDirectory() as tmp:
    for old,new,expected in [("","",0),("return (uint32_t)i;","return (uint32_t)i+1;",1),
                             ("if(!first)return (uint32_t)a;","if(!first)return 0;",4),
                             ("(x-y)","(y-x)",5)]:
        p = Path(tmp)/"trial.c"
        wide = src[src.index("/* Windows CRT wchar_t"):]
        p.write_text(prefix+src[:-len(wide)]+wide.replace(old,new,1)+checks)
        exe = p.with_suffix(".exe")
        subprocess.run(["clang","-O2","-std=c11","-Werror",p,"-o",exe],check=True)
        status = subprocess.run([exe],timeout=30).returncode
        if status != expected:
            raise RuntimeError((old,status))
        print("detected" if old else "matched 4096 UTF-16 pairs",old,status)
print("Hosted RAM only. No guest or real page tables.")
