"""Run from the X16 source root with clang. Supply stream reads to the real header inspector."""
import tempfile,subprocess
from pathlib import Path
src=Path('user/windows8/msi-plan147.c').read_text(encoding='utf8')
code=src[src.index('static unsigned exe_word147'):src.index('static const char *exe_source147')]
driver=r'''
#include <stdint.h>
#include <string.h>
typedef struct { unsigned bytes; } msi8_stream_reader;
static uint8_t input[1024];
static int calls,fail;
static int msi8_read_stream(msi8_stream_reader*r,uint64_t offset,void*out,unsigned size){
 if(offset>r->bytes||size>r->bytes-offset||size>64)return 0;
 if(++calls==fail)return 0;
 memcpy(out,input+offset,size);
 return 1;
}
CODE
static void put(unsigned i,unsigned x){input[i]=x;input[i+1]=x>>8;}
static int test(unsigned n,const char*expected){
 msi8_stream_reader r={n};calls=0;
 return !strcmp(exe_header147(&r),expected);
}
int main(void){
 const char*bad="invalid EXE header";
 input[0]='M';input[1]='Z';put(60,128);put(128,0x4550);
 put(132,0x14c);put(134,1);put(148,224);put(150,2);put(152,0x10b);
 if(!test(416,"x86 EXE"))return 1;
 if(!test(415,bad)||!test(63,bad))return 2;
 put(132,0x8664);if(!test(512,bad))return 3;
 put(152,0x20b);put(148,240);if(!test(512,"x64 EXE"))return 4;
 put(150,0x2002);if(!test(512,bad))return 5;
 put(150,2);put(134,0);if(!test(512,bad))return 6;
 put(134,1);put(128,0);if(!test(512,bad))return 7;
 put(128,0x4550);fail=2;if(!test(512,"source unavailable"))return 8;
 fail=1;if(!test(512,"source unavailable"))return 9;
 fail=0;put(132,0xaa64);if(!test(512,"unrecognized EXE machine"))return 10;
 memset(input+60,255,4);if(!test(512,bad))return 11;
 return 0;
}
'''
changes=[('original','','',0),('false x86','"x64 EXE"','"x86 EXE"',4),('ignore signature','exe_dword147(pe)!=0x4550','0',7),('allow DLL','(flags&0x2000)','0',5),('ignore magic','magic==0x20b','1',3),('ignore short sections','40ull*sections','0',2)]
with tempfile.TemporaryDirectory() as d:
 for name,old,new,expected in changes:
  if old and code.count(old)!=1:raise ValueError(name)
  p=Path(d)/'header.c'
  p.write_text(driver.replace('CODE',code.replace(old,new)))
  subprocess.run(['clang','-O2',p,'-o',p.with_suffix('.exe')],check=True)
  result=subprocess.run([p.with_suffix('.exe')]).returncode
  print(name,result)
  if result!=expected:raise ValueError(name)

