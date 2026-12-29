"""Compile production descriptor translation against bounded simulated guest memory."""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).resolve().parents[2]
src=(root/'kernel/windows8/security36.inc').read_text('utf8').split('static unsigned file_security36(')[0]
h=r"""
#include <stdint.h>
#include <stdio.h>
#include <string.h>
static unsigned char m[2048];
static int user8(uint64_t a,void *b,unsigned n,int write){
 if(a<64||a>sizeof(m)||n>sizeof(m)-a)return 1;
 if(write)memcpy(m+a,b,n);else memcpy(b,m+a,n);
 return 0;
}
"""
test=r"""
#define CHECK(x) if(!(x)){printf("rejected %d %s\n",__LINE__,#x);return 1;}
int main(void){
 unsigned result=0,n=0;
 for(unsigned d=0;d<4;++d){
  CHECK(encode_dacl36(d,0,0,128)==122);
  memcpy(&n,m+128,4);CHECK(n==(d?68u:20u));
  memset(m+256,0xcd,80);
  CHECK(!encode_dacl36(d,256,n,128)&&m[256+n]==0xcd);
  CHECK(!decode_dacl36(256,0,&result)&&result==d);
  CHECK(!decode_dacl36(256,1,&result)&&result==d);
 }
 unsigned addr=512;
 uint32_t sd[10]={0x40001,0,0,0,512,0,0,0,768,0};
 memcpy(m+256,sd,sizeof sd);
 unsigned acl[]={0x300002,2,0x140001,1,0x101,0x01000000,0,0x140000,0x10000000,0x101,0x01000000,0};
 memcpy(m+512,acl,sizeof acl);acl[3]=6;memcpy(m+768,acl,sizeof acl);
 CHECK(!decode_dacl36(256,1,&result)&&result==1);
 CHECK(!decode_dacl36(256,0,&result)&&result==2);
 m[addr+16]=2;CHECK(decode_dacl36(256,1,&result)==50);m[addr+16]=1;
 m[addr+9]=3;CHECK(decode_dacl36(256,1,&result)==50);m[addr+9]=0;
 m[addr+12]=2;CHECK(decode_dacl36(256,1,&result)==50);m[addr+12]=1;
 m[addr+2]=20;CHECK(decode_dacl36(256,1,&result)==1336);
 m[addr+4]=0;CHECK(!decode_dacl36(256,1,&result)&&result==3);
 m[addr]=0;CHECK(decode_dacl36(256,1,&result)==1336);
 m[256]=2;CHECK(decode_dacl36(256,1,&result)==1338);
 CHECK(decode_dacl36(2047,1,&result)==998);
 puts("ABI layouts, bounds, null and empty DACL, unsupported masks, inheritance and trustee passed");
 return 0;
}
"""
mutations=[('',''),('narrow?16:32','16'),('ace[2]!=0x101','0'),('ace[0]&0xff00','0'),
           ('ace[1]!=6','ace[1]!=2'),('if(!count){*mask=3;', 'if(!count){*mask=0;'),
           ('if(capacity<bytes)','if(capacity<=bytes)'),('fields[1]<8+20*count','0'),
           ('fields[0]!=2','0'),('if((header&0xffff)!=1)','if(0)')]
with tempfile.TemporaryDirectory() as d:
    p=Path(d)
    for i,(before,after) in enumerate(mutations):
        if before and src.count(before)!=1:raise ValueError(before)
        (p/'trial.c').write_text(h+src.replace(before,after)+test)
        subprocess.run(['clang','-Werror','-std=c11','trial.c','-o','trial.exe'],cwd=p,check=True)
        run=subprocess.run([p/'trial.exe'],text=True,capture_output=True,timeout=10)
        if run.returncode!=int(i>0) or (i and 'rejected' not in run.stdout):raise RuntimeError(i,run)
        print(i,run.stdout.strip(),flush=True)

