"""Run from X19 release source with Python 3, clang and (on Windows) lld-link.
Compile the production EXE action module and SHA-256. Simulate storage, MSI
stream access and child syscalls. This is not a loader, kernel or QEMU test.
Every mutation is confined to a disposable copy. No external executable runs.
"""
from pathlib import Path
import ctypes as c
import random, subprocess, tempfile, hashlib, sys

source=Path('user/windows8/msi-exe19.inc').read_bytes()
print('Production msi-exe19.inc SHA-256',hashlib.sha256(source).hexdigest())
adapter=r'''
#include "msi-actions147.h"
#include "msi-files147.h"
#include <engine/sha256.h>
#ifdef _WIN32
#define API __declspec(dllexport)
void *memcpy(void *a,const void *b,size_t n){for(size_t i=0;i<n;++i)((char*)a)[i]=((const char*)b)[i];return a;}
void *memset(void *a,int v,size_t n){for(size_t i=0;i<n;++i)((char*)a)[i]=(char)v;return a;}
int memcmp(const void *a,const void *b,size_t n){for(size_t i=0;i<n;++i)if(((const unsigned char*)a)[i]!=((const unsigned char*)b)[i])return 1;return 0;}
#else
#define API
#endif
#define ROOT "/Applications/Windows/{DEFC0101-142C-ABCD-E934-123456789012}"
#define DIR ROOT "/.EngacerMSI/stage"
#define STAGE DIR "/action.exe"
#define ALIAS "C:\\Program Files\\Demonstration"
#define PREFIX "\"" ALIAS "\\.EngacerMSI\\stage\\action.exe\" "
static w8_mailbox mailbox;
w8_mailbox *const job8=&mailbox;
static unsigned size,used,created,reads,starts,polls,yields,queries,closed,removed,problem,bad;
static const uint8_t *binary,*output;
static uint8_t disk[131072];
static char cmd[1200],trace[256];
static unsigned exit_seen;
enum {NORMAL,EXIT7,WRONG,DENIED,NO_DIGEST,STATUS,CORRUPT,SHORT,READ_ERROR,DELETE_ERROR,PREVIEW,EXISTS};
unsigned len8(const char*s){unsigned i=0;while(s[i])++i;return i;}
int equal8(const char*a,const char*b){return msip_same147(a,b);}
void copy8(char*d,const char*s,unsigned n){unsigned i=0;for(;i+1<n&&s[i];i++)d[i]=s[i];d[i]=0;}
void append8(char*d,const char*s,unsigned n){unsigned i=len8(d);if(i<n)copy8(d+i,s,n-i);}
void print8(const char*s){append8(trace,s,sizeof(trace));}
void number8(uint64_t x){exit_seen=(unsigned)x;}
unsigned msia_format147(msia_plan147*p,const char*t,char*out,unsigned n){return msip_format147(&p->properties,t,out,n,0,0);}
unsigned msi8_open_stream(const char *name,msi8_stream_reader*r){
 if(!equal8(name,"Binary.Worker"))return 0;
 r->bytes=size;return 1;
}
unsigned msi8_read_stream(void *r,uint64_t at,void *b,unsigned n){
 if(problem==READ_ERROR||at+n>size||n>4096)return 0;
 memcpy(b,binary+at,n);reads++;return 1;
}
void msi8_close_stream(msi8_stream_reader *r){}
int stat8(const char *p,w8_file_info *i){
 if(!equal8(p,STAGE))bad++;
 if(!created)return 2;
 i->kind=1;i->size=used;return 0;
}
unsigned msif_directory147(const char *p){return !equal8(p,DIR);}
int open8(const char *p,unsigned f){
 if(!equal8(p,STAGE)||f!=2||created)return -1;
 created=1;return 8;
}
int write8(int h,const void*b,unsigned n){
 if(h!=8||!created||used+n>sizeof(disk))return -1;
 if(problem==SHORT)return n-1;
 memcpy(disk+used,b,n);used+=n;return n;
}
int close8(int h){
 if(problem==CORRUPT)disk[used-1]^=1;
 return h!=8;
}
unsigned msif_hash147(const char *p,uint64_t n,uint8_t result[32]){
 if(!equal8(p,STAGE)||!created||used!=n)return 23;
 engine_sha256(disk,n,result);return 0;
}
int remove8(const char *p){
 if(!equal8(p,STAGE)||!created)return 2;
 removed++;
 if(problem==DELETE_ERROR)return 1;
 created=0;return 0;
}
uint64_t sys8(uint64_t op,uint64_t a,uint64_t b,uint64_t k,uint64_t d,uint64_t e){
 if(d||e)bad++;
 if(op==W8_SYS_CLOSE&&a==8&&b==1){created=0;return 0;}
 if(op==W8_SYS_MSI_CHILD19){
  w8_process_request *r=(void*)(uintptr_t)a;
  w8_process_result *o=(void*)(uintptr_t)b;
  ++starts;
  if(!created||used!=size||memcmp(disk,binary,size)||!equal8(r->source,STAGE)||
     !equal8(r->directory,ROOT)||!equal8(r->command,cmd)||r->flags||r->inherit147||
     r->environment||r->startup_flags147||k||starts!=1)bad++;
  if(problem==DENIED)return -5;
  o->process=72;o->thread=73;return 0;
 }
 if(op==W8_SYS_PROCESS_CLOSE&&a>=72&&a<=73){closed|=1u<<(a-72);return 0;}
 if(op==W8_SYS_PROCESS_STATUS&&a==72&&k==1){
  if(problem==STATUS)return -5;
  if(++polls<4)return 259;
  *(unsigned*)(uintptr_t)b=problem==EXIT7?7:0;return 0;
 }
 if(op==W8_SYS_YIELD){++yields;return 0;}
 if(op==W8_SYS_MSI_OUTPUT19&&a==72){
  queries++;
  if(polls!=4||closed!=2)bad++;
  memcpy((void*)(uintptr_t)b,output,32);
  if(problem==WRONG)((uint8_t*)(uintptr_t)b)[31]^=4;
  /* Write valid-looking bytes even on error so ignoring status is caught. */
  return problem==NO_DIGEST?-5:0;
 }
 bad++;return -87;
}
#include "msi-exe19.inc"
#define TEST(test,label) if(!(test))return label
static msia_plan147 plan;
static msica_item147 item;
static msia_action147 a={.kind=1026,.source="Worker",.target="[INPUT]"};
static void reset(unsigned x){
 used=created=reads=starts=polls=yields=queries=closed=removed=bad=0;problem=x;
 mailbox.command=x==PREVIEW?W8_PREVIEW:W8_INSTALL;
 trace[0]=0;exit_seen=100;
 if(x==EXISTS)created=1;
}
API const char *trial(const uint8_t *data,unsigned n,const char *arg,const char *hex,const uint8_t *sha){
 binary=data;size=n;output=sha;
 msip_item147 props[2]={{.block="INPUT",.value=(char*)arg},{.block="ENGACER_STDOUT_SHA256",.value=(char*)hex}};
 plan.actions=&a;plan.action_count=1;plan.properties.items=props;plan.properties.count=2;
 copy8(plan.product_root,ROOT,256);copy8(plan.program_alias,ALIAS,256);
 copy8(cmd,PREFIX,1200);append8(cmd,arg,1200);
 item.operation=19;
 plan.properties.count=1;
 TEST(command19(&plan,&a,item.data),"missing digest");
 plan.properties.count=2;
 props[1].value="Xb7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad";
 TEST(command19(&plan,&a,item.data),"malformed digest");
 props[1].value="e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855";
 TEST(command19(&plan,&a,item.data),"empty digest");
 props[1].value=(char*)hex;
 TEST(!command19(&plan,&a,item.data)&&equal8(cmd,item.data),"format");
 reset(PREVIEW);TEST(run19(&plan,0,&item)&&!starts&&!created,"preview");
 reset(EXISTS);TEST(run19(&plan,0,&item)&&!starts&&created&&!removed,"existing");
 reset(READ_ERROR);TEST(run19(&plan,0,&item)&&!starts&&!created,"read");
 reset(SHORT);TEST(run19(&plan,0,&item)&&!starts&&!created,"write");
 reset(CORRUPT);TEST(run19(&plan,0,&item)&&!starts,"corrupt stage");
 reset(DENIED);TEST(run19(&plan,0,&item)&&starts==1&&!bad&&!created,"launch denial");
 reset(STATUS);TEST(run19(&plan,0,&item)&&!queries&&!created&&closed==3&&!bad,"status error");
 reset(NO_DIGEST);TEST(run19(&plan,0,&item)&&queries==1&&!created&&closed==3&&!bad,"digest error");
 reset(EXIT7);TEST(run19(&plan,0,&item)==1603&&exit_seen==7&&queries==1&&!bad&&!created&&closed==3,"exit 7");
 reset(WRONG);TEST(run19(&plan,0,&item)==13&&exit_seen==0&&queries==1&&!bad&&!created&&closed==3,"wrong output");
 reset(DELETE_ERROR);TEST(run19(&plan,0,&item)==1117&&created&&removed==1,"cleanup failure");
 TEST(!stream19(&a,STAGE,0)&&created,"recovery match");
 disk[0]^=123;TEST(stream19(&a,STAGE,0)==2&&created,"recovery mismatch");
 reset(NORMAL);TEST(!run19(&plan,0,&item)&&exit_seen==0&&polls==4&&yields>=3&&queries==1&&closed==3&&
  !created&&!bad&&starts==1&&reads==(n+4095)/4096&&removed==1,"commit");
 return 0;
}
'''
changes=[
 ('empty digest','!memcmp(out,empty,32)?87:0','0'),
 ('preview','job8->command!=W8_INSTALL','0'),
 ('corrupt stage','memcmp(actual,hash,32)?(write?23:2):0','0'),
 ('digest error','result||sys8(W8_SYS_MSI_OUTPUT19,child.process,(uintptr_t)digest,0,0,0)','result||(sys8(W8_SYS_MSI_OUTPUT19,child.process,(uintptr_t)digest,0,0,0),0)'),
 ('exit 7','if(code)status=1603;','if(0)status=1603;'),
 ('wrong output','memcmp(expected,digest,32)','0'),
 ('cleanup failure','if(remove8(req.source))return 1117;','remove8(req.source);'),
 ('recovery mismatch','(write?23:2)','(write?23:0)'),
]
rng=random.Random(190147)
sizes=[1,4095,4096,4097,8192,8193,65535]+[rng.randint(10000,129999) for _ in range(8)]
with tempfile.TemporaryDirectory() as name:
 d=Path(name)
 flags=['-ffreestanding','-fno-builtin','-fno-stack-protector','-O2','-Wall','-Werror','-Iinclude','-Iuser/windows8','-DENGINE_M11','-DENGINE_M14']
 for index,(wanted,old,new) in enumerate([(None,None,None),*changes]):
  if old and source.count(old.encode())!=1:raise RuntimeError('mutation mismatch '+wanted)
  (d/'msi-exe19.inc').write_bytes(source.replace(old.encode(),new.encode()) if old else source)
  (d/'runner.c').write_bytes(adapter.encode())
  dll=d/('t%d.dll'%index)
  if sys.platform=='win32':
   objs=[]
   for unit in [d/'runner.c',Path('runtime/sha256.c')]:
    obj=d/(unit.stem+'.obj')
    subprocess.run(['clang','--target=x86_64-pc-windows-msvc',*flags,'-mno-stack-arg-probe','-c',unit,'-o',obj],check=True)
    objs.append(obj)
   subprocess.run(['lld-link','/dll','/noentry','/nodefaultlib','/out:'+str(dll),*objs],check=True)
  else:
   subprocess.run(['clang',*flags,'-fPIC','-shared',d/'runner.c','runtime/sha256.c','-o',dll],check=True)
  lib=c.CDLL(str(dll))
  lib.trial.argtypes=[c.c_char_p,c.c_uint,c.c_char_p,c.c_char_p,c.c_char_p]
  lib.trial.restype=c.c_char_p
  try:
   for n in ([8193] if wanted else sizes):
    data=rng.randbytes(n)
    arg=rng.randbytes(15).hex().encode()
    output=hashlib.sha256(b'out-'+arg)
    result=lib.trial(data,n,arg,output.hexdigest().encode(),output.digest())
    actual=result.decode() if result else None
    if actual!=wanted:raise RuntimeError((n,wanted,actual))
    print('rejected mutation '+wanted if wanted else f'accepted {n} bytes '+hashlib.sha256(data).hexdigest())
  finally:
   if sys.platform=='win32':
    import _ctypes
    _ctypes.FreeLibrary(lib._handle)
print('Host adapter only. Child, storage, MSI stream, and syscall results are simulated.')
