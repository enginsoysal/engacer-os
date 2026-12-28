"""Host exercise of the native PE32 adapter. Simulated pages and thread switches."""
from pathlib import Path
import tempfile,subprocess
root=Path('kernel/windows8')
api=(root/'pe32_apis1410.inc').read_text()
adapter=(root/'pe32_critical36.inc').read_text()
prefix=r'''
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define THREADS142 4
#define PE32_THUNKS1410 0x40000000u
enum {T142_READY=1,T142_PARK=3};
typedef struct {uint64_t rip,rsp;} trap_frame;
typedef struct {unsigned state,alertable;uint64_t address,deadline;} thread142;
static thread142 threads142[THREADS142];
static trap_frame context8;
static unsigned error,stopped,current142,w8_active=1,escapes;
static uint8_t mem[96];
static uint32_t thread_token142(unsigned i){return 0x40000100u+i;}
static void w8_escape(void){++escapes;}
static unsigned pe32_error1410(unsigned e,unsigned r){error=e;return r;}
static void finish8(unsigned e){stopped=e;}
static unsigned user_access142(uint64_t a,unsigned n,unsigned perm){
 return a<sizeof(mem)&&n<=sizeof(mem)-a&&perm==2;
}
static unsigned user8(uint64_t a,void *buf,unsigned n,unsigned write){
 if(!user_access142(a,n,2))return 1;
 if(write)memcpy(mem+a,buf,n);else memcpy(buf,mem+a,n);
 return 0;
}
'''+api[api.index('enum {'):api.index('typedef struct {const char *name;')]
trial=r'''
#define CHECK(q,label) do {if(!(q)){puts(label);return 1;}}while(0)
int main(void){
 trap_frame f={.rip=77,.rsp=7700};
 uint32_t a[3]={5,333,0x1000000};
 #define CALL(api) pe32_critical36(&f,X86_CS_##api##36,a)
 critical36 c;
 memset(mem,0xab,sizeof(mem));
 CHECK(CALL(EX),"init");
 memcpy(&c,mem+5,sizeof(c));
 CHECK(!c.owner&&!c.recursion&&c.lock==-1&&c.spin==333&&mem[4]==0xab&&mem[29]==0xab,"guard");
 a[2]=1;
 CHECK(!CALL(EX)&&error==87,"invalid flags");
 CHECK(CALL(ENTER)&&CALL(TRY),"enter");
 memcpy(&c,mem+5,sizeof(c));
 CHECK(c.owner==thread_token142(0)&&c.recursion==2,"recursive");
 current142=1;
 CHECK(!CALL(TRY)&&!escapes,"try");
 CHECK(!CALL(ENTER)&&escapes==1&&!w8_active&&threads142[1].state==T142_PARK,"blocked");
 CHECK(context8.rsp==f.rsp&&context8.rip==PE32_THUNKS1410+16*X86_CS_ENTER36&&
       threads142[1].deadline==UINT64_MAX&&threads142[1].address==17,"replay");
 current142=2;
 CHECK(!CALL(LEAVE)&&stopped,"not owner");stopped=0;
 CHECK(!CALL(DELETE)&&stopped,"busy");stopped=0;
 CHECK(!CALL(ENTER)&&escapes==2,"two waiters");
 threads142[3].state=T142_PARK;threads142[3].address=99;
 current142=0;
 CHECK(CALL(LEAVE)&&threads142[1].state==T142_PARK&&threads142[2].state==T142_PARK,"still owned");
 CHECK(CALL(LEAVE)&&threads142[1].state==T142_READY&&threads142[2].state==T142_READY&&
       threads142[3].state==T142_PARK,"targeted wake");
 current142=2;
 CHECK(CALL(ENTER),"reenter");
 current142=1;
 CHECK(!CALL(ENTER)&&escapes==3,"retry");
 current142=2;
 CHECK(CALL(LEAVE)&&threads142[1].state==T142_READY,"release");
 current142=1;
 CHECK(CALL(ENTER)&&CALL(LEAVE)&&CALL(DELETE)&&!stopped,"delete");
 CHECK(mem[4]==0xab&&mem[29]==0xab,"bounds");
 a[0]=74;
 CHECK(!CALL(INIT)&&stopped==0xc0000005u,"bad address");
 puts("matched");return 0;
}
'''
changes=[
 ('guard','c.spin=a[1]','c.spin=0'),
 ('invalid flags','~0x01000000u','~0x01000001u'),
 ('recursive','++c.recursion','c.recursion=1'),
 ('try','if(api==X86_CS_TRY36)return 0','if(api==X86_CS_TRY36)return 1'),
 ('blocked','t->state=T142_PARK','t->state=T142_READY'),
 ('replay','16u*X86_CS_ENTER36','16u*X86_CS_TRY36'),
 ('not owner','c.owner!=self||',''),
 ('busy','if(c.owner||c.recursion)','if(!c.owner&&c.recursion)'),
 ('still owned','if(!--c.recursion)','if(--c.recursion<=1)'),
 ('targeted wake','&&t->address==key',''),
 ('bad address','0xc0000005u','0xc0000006u'),
]
with tempfile.TemporaryDirectory() as work:
    for i,(expected,old,new) in enumerate([('matched',None,None)]+changes):
        if old and adapter.count(old)!=1:
            raise RuntimeError(old)
        source=adapter.replace(old,new) if old else adapter
        (Path(work)/'trial.c').write_text(prefix+source+trial)
        exe=Path(work)/f't{i}.exe'
        subprocess.run(['clang','-O2','-Wall','-Wextra','-Werror','trial.c','-o',exe],cwd=work,check=True)
        result=subprocess.run([exe],capture_output=True,text=True)
        if result.returncode!=int(i>0) or result.stdout.strip()!=expected:
            raise RuntimeError((i,expected,result))
        print(i,'rejected' if i else 'original',expected)

