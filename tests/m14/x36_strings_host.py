"""Compile the production adapter against simulated user memory."""
import hashlib
from pathlib import Path
import subprocess
import tempfile

path = Path(__file__).resolve().parents[2] / "kernel/windows8/pe32_strings36.inc"
print("pe32_strings36.inc",hashlib.sha256(path.read_bytes()).hexdigest())
src = path.read_text()
prefix = """
#include <stdint.h>
#include <string.h>
enum {X86_STRLEN36,X86_CRT_STRCMP36,X86_STRNCMP36,X86_STRCHR36,X86_STRRCHR36,X86_STRSTR36};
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
static unsigned offset(char *s){return s?(unsigned)(s-(char*)ram):0;}
static int sign(int x){return (x>0)-(x<0);}
#define CALL(api,x,y,z) pe32_strings36(api,(uint32_t[]){x,y,z})
int main(void){
 uint32_t seed=207531;
 for(unsigned i=0;i<4096;++i){
  unsigned n=i%800,m=i%47;
  char *a=(char*)ram+8191-n,*b=(char*)ram+16383-m;
  for(unsigned j=0;j<n;++j){seed=seed*1664525u+1013904223u;a[j]=(char)(125+(seed>>30));}
  for(unsigned j=0;j<m;++j){seed=seed*1664525u+1013904223u;b[j]=(char)(125+(seed>>30));}
  a[n]=0;b[m]=0;
  if(i%2&&n>=m)memcpy(a+n-m,b,m);
  unsigned x=offset(a),y=offset(b),c=i%9?125+i%4:0;
  if(CALL(X86_STRLEN36,x,0,0)!=n)return 1;
  if(CALL(X86_STRCHR36,x,c,0)!=offset(strchr(a,c)))return 2;
  if(CALL(X86_STRRCHR36,x,c,0)!=offset(strrchr(a,c)))return 3;
  if(CALL(X86_STRSTR36,x,y,0)!=offset(strstr(a,b)))return 4;
  if(sign((int)CALL(X86_CRT_STRCMP36,x,y,0))!=sign(strcmp(a,b)))return 5;
  if(sign((int)CALL(X86_STRNCMP36,x,y,i%6))!=sign(strncmp(a,b,i%6)))return 6;
 }
 if(fault)return 7;
 ram[16383]=1;CALL(X86_STRLEN36,16383,0,0);
 return fault==0xc0000005u?0:8;
}
"""
with tempfile.TemporaryDirectory() as tmp:
    for old,new,expected in [("","",0),("return (uint32_t)i;","return (uint32_t)i+1;",1),
                             ("if(!first)return (uint32_t)a;","if(!first)return 0;",4),
                             ("(x-y)","(y-x)",5),("i==args[2]","i>args[2]",6)]:
        p = Path(tmp)/"trial.c"
        p.write_text(prefix+src.replace(old,new,1)+checks)
        exe = p.with_suffix(".exe")
        subprocess.run(["clang","-O2","-std=c11","-Werror",p,"-o",exe],check=True)
        status = subprocess.run([exe],timeout=30).returncode
        if status != expected:
            raise RuntimeError((old,status))
        print("detected" if old else "matched 4096 pairs",old,status)
print("Hosted RAM only. No guest or real page tables.")
