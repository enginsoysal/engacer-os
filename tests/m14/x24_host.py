"""Run from X24 source root with Python 3 and clang.
Compiles production PE32 thread APIs, thread lookup and scheduler. Simulates
physical mappings, elapsed ticks, trap transitions, file handles and serial
output. No guest, FS selector load or preemption exercised on the host.
"""
from pathlib import Path
import tempfile, hashlib, subprocess

def read(name):
    p=Path(name)
    print(name,hashlib.sha256(p.read_bytes()).hexdigest())
    return p.read_text()

def portion(s,start,end):
    return s[s.index(start):s.index(end,s.index(start))]

def replace(s,old,new):
    if s.count(old)!=1:
        raise ValueError('snippet mismatch: '+old)
    return s.replace(old,new)

proc=read('kernel/windows8/process.c')
api=read('kernel/windows8/pe32_apis1410.inc')
calls=read('kernel/windows8/pe32_calls1410.inc')
thr=read('kernel/windows8/pe32_threads24.inc')
trap=read('include/engine/process.h')
source=r"""
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <setjmp.h>
#define NX (UINT64_C(1)<<63)
#define W8_THREAD_DUP_TAG1411 UINT64_C(0x1744000000000000)
#define RESERVED141 0x200
#define PAGE_UNCOMMITTED1411 (UINT64_C(1)<<53)
#define W8_X86_BASE 0x40000000u
"""
source+=portion(trap,'typedef struct {','_Static_assert')
source+=portion(api,'#define PE32_THUNKS1410','typedef struct {const char *name;')
source+=portion(proc,'#define THREADS142 ','#ifdef ENGINE_M14')
source+=portion(proc,'#define THREAD_STACK142','} thread142;')+'} thread142;\n'
source+=r"""
typedef struct {
 unsigned object,compat_exception[THREADS142],compat_signals36[THREADS142][3];unsigned compat_error[THREADS142];uint64_t tls24;
 unsigned event_generation24,events24[32];
 uint64_t thread_duplicates1411[16],thread_duplicate_targets1411[16];
 thread142 threads[THREADS142];
} private_space142;
typedef struct {unsigned primary_code,primary_done;} process_object142; static process_object142 process_objects142[1]; static void wake_process_waiters142(void){} static private_space142 space,*spaces142[]={&space};
static unsigned current142,active_space142,cursor142,generation142;
#define threads142 (spaces142[active_space142]->threads)
static trap_frame context8;
static uint8_t fx8[512];
static struct {unsigned process_id;} input8={63};
static jmp_buf escaped;
static unsigned w8_active,virtual_pages141,failmap;
static uint64_t ticks=314;
static uint64_t m3_clock_ticks(void){return ticks;}
static uint64_t now8(void){return ticks*100000;}
static void w8_escape(void){longjmp(escaped,1);}
static void finish8(unsigned code){(void)code;longjmp(escaped,2);}
static void serial_text(const char *text){(void)text;}
static void serial_hex(uint64_t u){(void)u;}
static uint64_t entries[131072];
static _Alignas(4096) uint8_t memory[512][4096];
static unsigned used[512];
static uint64_t *pte8(uint64_t a,unsigned create){
 (void)create;
 if(a<0x40000000||a>=0x60000000)return NULL;
 return &entries[(a-0x40000000)>>12];
}
static void free_owned8(uint64_t page){
 for(unsigned i=0;i<512;i++)if(used[i]&&page==(uintptr_t)memory[i]){used[i]=0;return;}
 __builtin_trap();
}
static unsigned map8(uint64_t a,uint64_t n,unsigned flags){
 if((failmap&&!--failmap)||n%4096||a%4096)return 1;
 for(unsigned i=0;i<n;i+=4096)if(!pte8(a+i,0)||*pte8(a+i,0))return 1;
 for(unsigned i=0;i<n;i+=4096){
  unsigned j=0;while(j<512&&used[j])++j;
  if(j==512)__builtin_trap();
  used[j]=1;memset(memory[j],0,4096);virtual_pages141++;
  *pte8(a+i,0)=(uintptr_t)memory[j]|5|(flags&2)|((flags&4)?0:NX);
 }
 return 0;
}
static unsigned user_range8(uint64_t a,uint64_t n){return a>=0x40000000&&a<0x60000000&&n<=0x60000000-a;}
static void account_memory1411(int r,int c){(void)r;(void)c;}
static void ui_thread_release144(unsigned p,unsigned i){(void)p;(void)i;}
static unsigned user8(uint64_t a,void *buf,unsigned n,unsigned write){
 for(unsigned i=0;i<n;++i){
  uint64_t *p=pte8(a+i,0);
  if(!p||!(*p&1)||(write&&!(*p&2)))return 1;
  uint8_t *b=(void*)(uintptr_t)((*p&UINT64_C(0x000ffffffffff000))+((a+i)&4095));
  if(write)*b=((uint8_t*)buf)[i];else ((uint8_t*)buf)[i]=*b;
 }
 return 0;
}
"""
source+=portion(proc,'static unsigned user_access142(','static unsigned user8(')
source+=portion(proc,'static uint64_t thread_token142(','#ifdef ENGINE_M14')
source+=portion(proc,'static void save_thread142(','extern void w8_enter')
source+=portion(proc,'static void reap_threads142(void){','#ifdef ENGINE_M14')
source+=portion(calls,'static unsigned pe32_error1410(', '#include "pe32_memory22.inc"')
source+=portion(api,'typedef struct {const char *name;','static unsigned pe32_string25(')
source+=portion(api,'static unsigned pe32_install_thunks1410(','static inline unsigned pe32_start1410(')
ex=read('kernel/windows8/pe32_exception1410.inc')
source+=portion(ex,'static unsigned pe32_executable1410(', 'static unsigned pe32_set_filter1410(')
source+=thr
source+='static uint32_t gate(trap_frame *frame){\n'
# This harness covers adapter validation and thread/event dispatch. Omit
# unrelated file, process, pipe and path handlers from the simulated kernel.
source+=portion(calls,' uint32_t api=(uint32_t)frame->rax-', ' if(spaces142[active_space142]->seal_mask36)')
source+=portion(calls,' if(api>=X86_THREAD24&&api<=X86_TLS_FREE24)', ' switch(api){')
source+=' switch(api){\n'+portion(calls,' case X86_CLOSE_HANDLE1410:{','  int file=file_handle143(args[0]);')+'break;} default:break;}return UINT32_MAX;}\n'
tests=r"""
#define CHECK(x,msg) do { if(!(x)){puts(msg);return 1;} } while(0)
static uint32_t word(uint32_t address){
 uint32_t result;
 if(user8(address,&result,4,0))__builtin_trap();
 return result;
}
static uint32_t invoke(unsigned api,uint32_t *args){
 trap_frame f={.rax=PE32_GATE_FIRST1410+api,.rip=0x40000007+api*16,.cs=0x3b,.ss=0x23,
               .rsp=threads142[current142].top-128,.rflags=0x202};
 if(user8(f.rsp+4,args,24,1))__builtin_trap();
 w8_active=1;
 int e=setjmp(escaped);
 if(e==1){save_thread142();return 0xf0000010;}
 if(e==2)return 0xf0000020;
 return gate(&f);
}
#define call(api,...) invoke(api,(uint32_t[6]){__VA_ARGS__})
#define WAIT(h,t) call(X86_WAIT24,h,t)
#define CLOSE(h) call(X86_CLOSE_HANDLE1410,h)
#define BLOCK 0xf0000010u
#define ERR space.compat_error[current142]
int main(void){
 threads142[0]=(thread142){.state=T142_READY,.teb=0x5fe00000,.low=0x5fef0000,.top=0x5ff00000,.generation=++generation142};
 CHECK(!pe32_install_thunks1410()&&!map8(0x41000000,4096,5)&&!map8(0x5fe00000,4096,3)&&!map8(0x5fef0000,65536,3),"fixture");
 uint32_t output=0x5fe00300;
 CHECK(word(0x40000fc4)==0x14100000+X86_EXIT_THREAD24,"return gate");
 unsigned root=call(X86_TID24,0);
 CHECK(root==0x40000100,"primary id");
 unsigned tls=call(X86_TLS_ALLOC24,0);
 CHECK(tls<64&&call(X86_TLS_SET24,tls,0xdeadbeef)&&call(X86_TLS_GET24,tls)==0xdeadbeef,"root TLS");
 CHECK(!call(X86_THREAD24,0,0,output,234,0,output),"bad entry");
 unsigned baseline=virtual_pages141;
 for(unsigned i=1;i<=1;++i){
  failmap=i;
  CHECK(!call(X86_THREAD24,0,0,0x41000110,234,0,output)&&!threads142[1].state&&virtual_pages141==baseline,"rollback");
 }
 unsigned first=call(X86_THREAD24,0,0,0x41000110,234,0,output);
 CHECK(first&&first!=root&&word(output)==first,"create");
 thread142 *t=threads142+1;
 CHECK(t->state==T142_READY&&t->frame.rip==0x41000110&&t->frame.cs==0x3b&&t->frame.ss==0x23,"worker");
 CHECK(word(t->frame.rsp)==0x40000fc0&&word(t->frame.rsp+4)==234&&((t->frame.rsp+4)&15)==0,"arguments");
 CHECK(t->teb!=0x5fe00000&&word(t->teb+24)==t->teb&&word(t->teb+32)==63&&word(t->teb+36)==first,"TEB");
 CHECK(word(t->teb+4)==t->top&&word(t->teb+8)==t->low&&t->top>t->low,"stack");
 CHECK(call(X86_STATUS24,first,output)&&word(output)==259&&WAIT(first,0)==258,"active");
 uint16_t before=0xdabc,after=0;
 CHECK(!user8(0x5fe00ffe,&before,2,1)&&!call(X86_STATUS24,first,0x5fe00ffe)&&ERR==998&&
       !user8(0x5fe00ffe,&after,2,0)&&after==before,"split status");
 ERR=99;cursor142=1;
 CHECK(choose_thread142()&&current142==1&&context8.rip==0x41000110&&call(X86_TID24,0)==first,"schedule");
 ERR=17;
 CHECK(!call(X86_TLS_GET24,tls)&&!ERR&&space.compat_error[0]==99,"fresh TLS");
 CHECK(call(X86_TLS_SET24,tls,37)&&call(X86_TLS_GET24,tls)==37,"worker TLS");
 CHECK(choose_thread142()&&current142==0&&call(X86_TLS_GET24,tls)==0xdeadbeef,"private TLS");
 CHECK(call(X86_TLS_FREE24,tls)&&!call(X86_TLS_SET24,tls,3)&&ERR==87,"free TLS");
 CHECK(call(X86_TLS_ALLOC24,0)==tls&&!call(X86_TLS_GET24,tls),"root clear");
 current142=1;
 CHECK(!call(X86_TLS_GET24,tls),"worker clear");
 current142=0;
 unsigned h=call(X86_EVENT24,0,0,1,0);
 CHECK(h&&WAIT(h,0)==0&&WAIT(h,0)==258,"auto");
 unsigned m=call(X86_EVENT24,0,1,0,0);
 CHECK(m&&m!=h&&call(X86_SET24,m)&&!WAIT(m,0)&&!WAIT(m,0)&&call(X86_RESET24,m)&&WAIT(m,0)==258,"manual");
 CHECK(WAIT(h,20)==BLOCK&&!w8_active&&threads142[0].state==T24_WAIT,"sleep");
 ++ticks;
 CHECK(choose_thread142()&&current142==1&&threads142[0].state==T24_WAIT,"not early");
 ++ticks;cursor142=0;
 CHECK(choose_thread142()&&current142==0&&context8.rax==258,"timeout");
 CHECK(WAIT(h,UINT32_MAX)==BLOCK&&choose_thread142()&&current142==1,"wait");
 CHECK(call(X86_SET24,m)&&threads142[0].state==T24_WAIT,"different event");
 CHECK(call(X86_SET24,h)&&threads142[0].state==T142_READY&&threads142[0].frame.rax==0&&WAIT(h,0)==258,"wake");
 current142=0;
 CHECK(WAIT(first,UINT32_MAX)==BLOCK&&choose_thread142()&&current142==1,"join");
 CHECK(call(X86_EXIT_THREAD24,73)==BLOCK&&threads142[0].state==T142_READY&&threads142[0].frame.rax==0,"exit");
 current142=0;
 CHECK(WAIT(first,0)==0&&call(X86_STATUS24,first,output)&&word(output)==73,"result");
 CHECK(CLOSE(first)&&!CLOSE(first),"close thread");
 reap_threads142();
 CHECK(!t->state&&virtual_pages141==baseline,"reap");
 CHECK(word(0x40000000+X86_CRT_BEGIN36*16+7)%256==0xc3&&word(0x40000000+X86_CRT_END36*16+7)%256==0xc3,"cdecl");
 CHECK(!call(X86_CRT_BEGIN36,0,0,0x41000110,123,128,output)&&ERR==50&&!t->state,"invalid CRT flags");
 unsigned crt=call(X86_CRT_BEGIN36,0,0,0x41000110,345,0,output);
 CHECK(crt&&crt!=first&&word(output)==crt&&word(t->frame.rsp+4)==345,"CRT entry");
 current142=1;
 CHECK(call(X86_CRT_END36,0xbadc0de)==BLOCK,"CRT exit");
 current142=0;
 CHECK(!WAIT(crt,0)&&call(X86_STATUS24,crt,output)&&word(output)==0xbadc0de&&CLOSE(crt),"CRT result");
 reap_threads142();
 CHECK(!t->state&&virtual_pages141==baseline,"CRT reap");
 unsigned second=call(X86_THREAD24,0,0,0x41000110,123,0,output);
 CHECK(second&&second!=first&&WAIT(first,0)==UINT32_MAX&&ERR==6&&WAIT(second,0)==258,"stale thread");
 CHECK(CLOSE(h)&&!CLOSE(h),"close event");
 unsigned later=call(X86_EVENT24,0,0,0,0);
 CHECK(later&&later!=h&&WAIT(h,0)==UINT32_MAX&&ERR==6&&!call(X86_SET24,h)&&WAIT(later,0)==258,"stale event");
 unsigned third=call(X86_THREAD24,0,0,0x41000110,567,0,output);
 CHECK(third&&third!=second&&threads142[1].teb!=threads142[2].teb,"second worker");
 CHECK(call(X86_RESET24,m)&&WAIT(m,UINT32_MAX)==BLOCK,"manual block");
 current142=1;
 CHECK(WAIT(m,UINT32_MAX)==BLOCK,"manual block");
 current142=2;
 CHECK(call(X86_SET24,m)&&threads142[0].state==T142_READY&&threads142[1].state==T142_READY,"broadcast");
 current142=0;
 CHECK(WAIT(later,UINT32_MAX)==BLOCK,"auto block");
 current142=1;
 CHECK(WAIT(later,UINT32_MAX)==BLOCK,"auto block");
 current142=2;
 CHECK(call(X86_SET24,later)&&((threads142[0].state==T142_READY)+(threads142[1].state==T142_READY))==1,"one waiter");
 CHECK(call(X86_SET24,later)&&threads142[0].state==T142_READY&&threads142[1].state==T142_READY,"next waiter");
 current142=0;
 CHECK(WAIT(later,10)==BLOCK,"timed wait");
 ++ticks;current142=1;
 CHECK(call(X86_SET24,later)&&threads142[0].state==T142_READY&&threads142[0].frame.rax==258&&WAIT(later,0)==0,"late event");
 for(unsigned i=1;i<64;i++)CHECK(call(X86_TLS_ALLOC24,0)==i,"TLS capacity");
 CHECK(call(X86_TLS_ALLOC24,0)==UINT32_MAX&&ERR==8,"TLS exhausted");
 CHECK(call(X86_TLS_SET24,63,41)&&call(X86_TLS_GET24,63)==41,"high TLS");
 current142=0;
 CHECK(!call(X86_TLS_GET24,63),"high TLS private");
 puts("matched");return 0;
}
"""

mutants=[
 ("cdecl","library==2&&i!=X86_THROW36","library==2&&i!=X86_THROW36&&i!=X86_CRT_END36"),
 ("invalid CRT flags","if(api==X86_CRT_BEGIN36)return create24(args);","if(api==X86_CRT_BEGIN36)return 1;"),
 ("CRT exit","if(api==X86_CRT_END36)return pe32_thread24(frame,X86_EXIT_THREAD24,args);","if(api==X86_CRT_END36)return 0;"),
 ("split status","if(!user_access142(a[1],4,2))return pe32_error1410(998,0);",""),
 ("arguments","t->frame.rsp=top-20;","t->frame.rsp=top-8;"),
 ("return gate","exit_call=PE32_GATE_FIRST1410+X86_EXIT_THREAD24","exit_call=PE32_GATE_FIRST1410+X86_EXIT1410"),
 ("arguments","PE32_THREAD_RETURN24,a[3]","PE32_THREAD_RETURN24,a[4]"),
 ("TEB","top,0,input8.process_id,tid","top,0,input8.process_id,tid+1"),
 ("worker","t->frame.cs=0x3b","t->frame.cs=0x1b"),
 ("fresh TLS","self->teb+0x100+h*4","threads142[0].teb+0x100+h*4"),
 ("worker clear","j<THREADS142;++j","j<1;++j"),
 ("free TLS","space->tls24&=","space->tls24|="),
 ("auto","if(!manual)*event","if(manual)*event"),
 ("manual","a[1]?0x10000000u:0","0"),
 ("timeout","T24_WAIT)?258:0","T24_WAIT)?0:0"),
 ("different event","||t->address!=handle","||t->address==handle+10000u"),
 ("result","threads142[slot].code:259","0:259"),
 ("broadcast","wake24(h,manual)","wake24(h,0)"),
 ("one waiter","if(!all)break;","if(all>1)break;"),
 ("late event","now>=t->deadline){t->frame.rax=258","now>t->deadline){t->frame.rax=258"),
 ("stale event","(*event&0x8fffffffu)==h","(*event&&(*event&31)==(h&31))"),
]
with tempfile.TemporaryDirectory() as tmp:
    d=Path(tmp)
    for i,(wanted,old,new) in enumerate([("matched",None,None)]+mutants):
        (d/"host.c").write_text((replace(source,old,new) if old else source)+tests)
        exe=f"trial{i}.exe"
        subprocess.run(["clang","-Wall","-Wextra","-Werror","-O2","host.c","-o",exe],cwd=d,check=True)
        result=subprocess.run([str(d/exe)],cwd=d,text=True,capture_output=True,timeout=10)
        if result.returncode!=int(bool(i)) or result.stdout.strip()!=wanted:
            raise RuntimeError((i,wanted,result))
        print("detected" if i else "production",i,wanted,repr(old))



print("Validated worker TEB, stack and alignment, status, join, cleanup, dynamic TLS, events, stale handles, scheduler and deadlines.")
print("Mappings, ticks, trap transitions, serial and UI simulated. No guest or real preemption exercised.")
