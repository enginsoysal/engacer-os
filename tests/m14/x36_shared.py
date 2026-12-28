"""Run in the source root. Real shared algorithms and x86 adapter.
Guest page transfers, a file with a synthetic size, and a file handle are simulated.
"""
from pathlib import Path
import tempfile,subprocess
root=Path('kernel/windows8')
api=(root/'pe32_apis1410.inc').read_text()
shared=Path('include/engine/winshared36.h').read_text()
bridge=(root/'pe32_shared36.inc').read_text()
code=r'''
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define BASE 0x48000000u
static uint8_t mem[8192];
static unsigned error,limit=sizeof(mem);
static int user_access142(uint64_t a,unsigned n,unsigned perm){
 (void)perm;
 return a>=BASE&&a-BASE<limit&&n<=limit-(a-BASE);
}
static unsigned user8(uint64_t a,void *buf,unsigned n,unsigned write){
 if(!user_access142(a,n,write))return 1;
 if(write)memcpy(mem+(a-BASE),buf,n);else memcpy(buf,mem+(a-BASE),n);
 return 0;
}
static uint32_t pe32_error1410(unsigned e,uint32_t result){error=e;return result;}
static int file_handle143(unsigned h){return h==121?0:-1;}
static struct {unsigned object;} files8[1];
static struct {uint64_t size;} obj,*file_objects143[]={&obj};
''' + api[api.index('enum {'):api.index('typedef struct {const char *name;')] + bridge.replace('#include <engine/winshared36.h>',shared)
text=(root/'pe32_text36.inc').read_text()
code+=text.replace('#include <engine/wintext36.h>',Path('include/engine/wintext36.h').read_text())
checks=r'''
#define CHECK(x,id) do{if(!(x)){puts(id);return 1;}}while(0)
#define call(id,x,y,z) pe32_shared36(id,(uint32_t[]){x,y,z})
int main(void){
 for(unsigned wide=0;wide<2;++wide)for(unsigned extended=0;extended<2;++extended){
  unsigned base=wide?276:148,bytes=base+extended*8;
  uint32_t profile[72];memset(profile,0xa5,sizeof(profile));profile[0]=bytes;
  version_profile148(profile,bytes,base+8);
  CHECK(profile[0]==bytes&&profile[1]==6&&profile[2]==1&&profile[3]==7601&&profile[4]==2,"version fields");
  for(unsigned k=20;k<bytes;k++)CHECK(((uint8_t*)profile)[k]==(extended&&k==bytes-2),"version payload");
  CHECK(profile[bytes/4]==0xa5a5a5a5,"version boundary");
 }
 CHECK(call(X86_SCALE36,-7,3,2)==(uint32_t)-11&&call(X86_SCALE36,7,3,-2)==(uint32_t)-11,"round");
 CHECK(call(X86_SCALE36,2,INT32_MAX,1)==UINT32_MAX&&call(X86_SCALE36,8,1,0)==UINT32_MAX,"overflow");
 CHECK(call(X86_VERSION36,0,0,0)==((7601u<<16)|0x0106),"profile");
 for(unsigned i=0;i<6;i++){
  unsigned wide=i<3,unit=wide?2:1,api=X86_SYSW36+i;
  const char *path=i%3?"C:\\Windows":"C:\\Windows\\System32";
  unsigned n=(unsigned)strlen(path);
  for(unsigned cap=0;cap<32;cap++){
   memset(mem,0xa5,sizeof(mem));error=201;
   unsigned got=call(api,BASE+41,cap,0);
   CHECK(got==(cap<=n?n+1:n)&&error==201,"capacity");
   for(unsigned j=0;j<sizeof(mem);++j){
    uint8_t value=0xa5;
    if(cap>n&&j>=41&&j<41+(n+1)*unit)value=(j-41)%unit?0:(uint8_t)path[(j-41)/unit];
    CHECK(mem[j]==value,"guard");
   }
  }
  memset(mem,0xcd,sizeof(mem));error=0;
  CHECK(!call(api,BASE+8190,100,0)&&error==998&&mem[8190]==0xcd,"split output");
  CHECK(!call(api,0,100,0)&&error==87,"null output");
 }
 memset(mem,1,sizeof(mem));
 mem[4095]=0;mem[4096]=0;mem[4097]=0;
 CHECK(call(X86_LENW36,BASE+4091,0,0)==2,"split unit");
 mem[4095]=65;mem[4098]=0;
 CHECK(call(X86_LENW36,BASE+4091,0,0)==3,"split unit");
 memset(mem,1,sizeof(mem));mem[4095]=0;mem[4097]=mem[4098]=0;
 CHECK(call(X86_LENW36,BASE+4095,0,0)==1,"nonascii");
 limit=4096;error=0;
 CHECK(!call(X86_LENW36,BASE+4095,0,0)&&error==998,"unmapped");
 CHECK(call(X86_LENA36,BASE+4091,0,0)==4,"last byte");
 error=0;CHECK(!call(X86_LENA36,UINT32_MAX,0,0)&&error==998,"bad address");
 obj.size=UINT64_C(0x103ffffffff);
 uint32_t high=0;error=123;
 CHECK(call(X86_FILESIZE36,121,BASE,0)==UINT32_MAX&&error==0,"low word");
 memcpy(&high,mem,4);CHECK(high==0x103,"high word");
 CHECK(call(X86_FILESIZE36,122,0,0)==UINT32_MAX&&error==6,"invalid handle");
 CHECK(call(X86_FILESIZE36,121,BASE+4095,0)==UINT32_MAX&&error==998,"high output");
 limit=sizeof(mem);
 memset(mem,0xa5,sizeof(mem));
 uint8_t sample[]={65,0xf0,0x9f,0x8c,0x8d,0,90};
 uint16_t wide[]={65,0xd83c,0xdf0d,0,90};
 uint16_t native[5];unsigned err64=0;
 memcpy(mem+4094,sample,7);
 uint32_t mb[8]={65001,8,BASE+4094,7,BASE+17,5};
 CHECK(pe32_text36(X86_MB36,mb)==5&&!memcmp(mem+17,wide,10)&&mem[27]==0xa5,"mb data");
 CHECK(win_mb36(&err64,65001,8,(char*)sample,7,native,5)==5&&!memcmp(native,wide,10),"native data");
 mb[3]=UINT32_MAX;
 CHECK(pe32_text36(X86_MB36,mb)==4,"mb terminated");
 uint32_t wc[8]={65001,128,BASE+17,5,BASE+300,7,0,0};
 CHECK(pe32_text36(X86_WC36,wc)==7&&!memcmp(mem+300,sample,7)&&mem[307]==0xa5,"wc data");
 wc[5]=6;error=0;
 CHECK(!pe32_text36(X86_WC36,wc)&&error==122,"short");
 wc[5]=0;wc[4]=0;CHECK(pe32_text36(X86_WC36,wc)==7,"size");
 uint16_t pair[2]={65,66};
 uint32_t sub[8]={1252,0,BASE+64,2,BASE+400,1,0,BASE+500};
 for(unsigned expected=0;expected<=1;++expected){
  if(expected)pair[1]=0x6f22;
  memcpy(mem+64,pair,4);
  memset(mem+500,0x77,5);
  memset(mem+400,0x77,2);
  uint32_t flag;
  CHECK(!pe32_text36(X86_WC36,sub)&&error==122,"cp short");
  memcpy(&flag,mem+500,4);
  CHECK(flag==expected&&mem[504]==0x77&&mem[400]=='A'&&mem[401]==0x77,"cp flag");
 }
 mb[2]=BASE+8191;mb[3]=3;
 CHECK(!pe32_text36(X86_MB36,mb)&&error==998,"span");
 uint8_t malformed[]={0xe2,0x82,65};
 memcpy(mem+4094,malformed,3);
 mb[2]=BASE+4094;
 CHECK(!pe32_text36(X86_MB36,mb)&&error==1113,"strict");
 mb[1]=0;
 CHECK(pe32_text36(X86_MB36,mb)==2&&mem[17]==0xfd&&mem[18]==0xff&&mem[19]==65,"replace");
 memcpy(mem+110,wide,10);
 uint32_t copy[2]={BASE+220,BASE+110};
 CHECK(pe32_text36(X86_STRCPY36,copy)==BASE+220&&!memcmp(mem+110,mem+220,8),"copy");
 CHECK(pe32_text36(X86_STRCAT36,copy)==BASE+220&&!memcmp(mem+110,mem+226,8),"append");
 CHECK(pe32_text36(X86_STRCMP36,copy)==1,"compare");
 uint64_t times[2]={UINT64_C(0x8000000000000000),UINT64_C(0x7fffffffffffffff)};
 memcpy(mem+1000,times,16);
 CHECK(pe32_text36(X86_CMPTIME36,(uint32_t[]){BASE+1000,BASE+1008})==1,"unsigned time");
 puts("matched");return 0;
}
'''
mutants=[
 ('version fields','fields[3]=windows_build148','fields[3]=0'),
 ('version payload','[extended_size-2]=windows_product148','[extended_size-2]=0'),
 ('version boundary','i=4;i<bytes;++i','i=4;i<=bytes;++i'),
 ('cp flag','replaced|=changed;', 'replaced&=changed;'),
 ('mb data','0xd800+(value>>10)','0xd801+(value>>10)'),
 ('replace','*scalar=0xfffd','*scalar=0xfffc'),
 ('strict','if((flags&8)||cp!=65001)','if((flags&16)||cp!=65001)'),
 ('append','target=a[0]+(uint64_t)prefix*2','target=a[0]+(uint64_t)prefix'),
 ('unsigned time','user8(a[1],&right,8,0)','user8(a[0],&right,8,0)'),
 ('round','magnitude+divisor/2','magnitude'),
 ('profile','windows_minor148<<8','windows_minor148<<9'),
 ('capacity','capacity<units','capacity+1<units'),
 ('guard','result->bytes=units*','result->bytes=(units-1)*'),
 ('split unit','if(width==2)take=take==1?2:take&~1u;', 'if(width==2)take=take==1?2:take;'),
 ('nonascii','width==2&&p[1]','0'),
 ('high word','bytes>>32','bytes>>31'),
 ('invalid handle','pe32_error1410(6,UINT32_MAX)','pe32_error1410(5,UINT32_MAX)'),
]
with tempfile.TemporaryDirectory() as work:
    for i,(wanted,old,new) in enumerate([('matched',None,None)]+mutants):
        if old and code.count(old)!=1:raise RuntimeError(old)
        trial=Path(work)/f't{i}.exe'
        (Path(work)/'trial.c').write_text((code.replace(old,new) if old else code)+checks)
        subprocess.run(['clang','-O2','-Wall','-Wextra','-Werror','trial.c','-o',trial],cwd=work,check=True)
        r=subprocess.run([trial],capture_output=True,text=True,timeout=10)
        if r.returncode!=int(bool(i)) or r.stdout.strip()!=wanted:raise RuntimeError((i,wanted,r))
        print(i,'rejected' if i else 'original',wanted)

