"""Compile the production adapter against simulated user memory."""
import hashlib
from pathlib import Path
import subprocess
import tempfile

path = Path(__file__).resolve().parents[2] / "kernel/windows8/pe32_bytes36.inc"
print("pe32_bytes36.inc",hashlib.sha256(path.read_bytes()).hexdigest())
src = path.read_text()
prefix = """
#include <stdint.h>
#include <string.h>
enum {X86_COPY36,X86_MEMMOVE36,X86_FILL36,X86_COMPARE36};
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
int main(void){
 for(unsigned n=0;n<6000;++n){
  unsigned dst=n%2?4047:4097,src=n%2?4097:4047;
  for(unsigned i=0;i<sizeof(ram);++i)ram[i]=reference[i]=(i*37u+n+i/31)&255;
  memmove(reference+dst,reference+src,n);
  if(pe32_bytes36(X86_MEMMOVE36,(uint32_t[]){dst,src,n})!=dst||memcmp(reference,ram,sizeof(ram)))return 1;
  memcpy(reference+10000,reference+7,n);
  if(pe32_bytes36(X86_COPY36,(uint32_t[]){10000,7,n})!=10000||memcmp(reference,ram,sizeof(ram)))return 2;
  if(pe32_bytes36(X86_COMPARE36,(uint32_t[]){10000,7,n}))return 3;
  if(n){
   ram[10000+n-1]=255;ram[7+n-1]=0;
   if((int32_t)pe32_bytes36(X86_COMPARE36,(uint32_t[]){10000,7,n})<=0)return 4;
   if((int32_t)pe32_bytes36(X86_COMPARE36,(uint32_t[]){7,10000,n})>=0)return 5;
  }
  memcpy(reference,ram,sizeof(ram));memset(reference+dst,0x1af,n);
  if(pe32_bytes36(X86_FILL36,(uint32_t[]){dst,0x1af,n})!=dst||memcmp(reference,ram,sizeof(ram)))return 6;
 }
 if(fault)return 7;
 pe32_bytes36(X86_FILL36,(uint32_t[]){2,15,2});
 if(fault!=0xc0000005u)return 8;
 return 0;
}
"""
with tempfile.TemporaryDirectory() as tmp:
    for old,new in [("",""), ("reverse?","0?"), ("left[i]-bytes[i]","bytes[i]-left[i]"),
                    ("(uint8_t)src","0"), ("goto fault;","return 0;")]:
        p = Path(tmp)/"trial.c"
        p.write_text(prefix+src.replace(old,new,1)+checks)
        exe = p.with_suffix(".exe")
        subprocess.run(["clang","-O2","-std=c11","-Werror",p,"-o",exe],check=True)
        status = subprocess.run([exe],timeout=30).returncode
        if status != {"":0,"reverse?":1,"left[i]-bytes[i]":4,"(uint8_t)src":6,"goto fault;":8}[old]:
            raise RuntimeError((old,status))
        print("detected" if old else "matched 6000 lengths",old,status)
print("Hosted RAM only. No guest or real page tables.")
