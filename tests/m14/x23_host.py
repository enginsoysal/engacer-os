"""Run from X23 source root. Python 3 and clang required.
Tests production i386 exception code, the resume section of the gate and
fallback status mapper. Simulates mapped pages, trap arrival, callback logic
and exit. No CPU exception, real guest, scheduler or disk exercised here.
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

exc=read('kernel/windows8/pe32_exception1410.inc')
api=read('kernel/windows8/pe32_apis1410.inc')
calls=read('kernel/windows8/pe32_calls1410.inc')
fallback=read('kernel/windows8/exception142.inc')
trap=read('include/engine/process.h')
abi=read('include/engine/winexception32_1410.h')
source=r"""
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define NX (UINT64_C(1)<<63)
"""
source+=portion(trap,'typedef struct {','_Static_assert')
source+=portion(api,'#define PE32_THUNKS1410','enum {')
source+=r"""
typedef struct { unsigned compat_error[2],compat_filter;uint64_t compat_exception[2]; } private_space142;
typedef struct {uint64_t low,top,committed_stack_low,stack_guarantee,teb;} thread142;
static thread142 threads142[2];
static unsigned current142=1,active_space142=1;
static private_space142 space,other,*spaces142[]={&other,&space};
static struct {unsigned process_id;} input8;
static void serial_text(const char *text){(void)text;}
static void serial_hex(uint64_t u){(void)u;}
static int user_access142(uint64_t a,unsigned n,unsigned access){
 if(access==1)return (a==0x5000ff80&&n==1)||(a==0x41000110&&n==16);
 return n==1&&access==2&&a>=0x4fff0000&&a<0x60000000&&a!=0x50004000;
}
static unsigned terminated,exit_code,mapped,no_map,deny_read,deny_write;
static uint8_t memory[8192];
static uint64_t executable=5,noncode=7|NX;
static uint64_t *pte8(uint64_t a,unsigned create){
 (void)create;
 if(a==0x40001010)return &executable;
 if(a>=0x41000000&&a<0x41001000)return &executable;
 if(a>=0x5fd02000&&a<0x5fd04000&&mapped)return &noncode;
 return NULL;
}
static unsigned map8(uint64_t a,uint64_t n,unsigned flags){
 if(no_map||mapped||a!=0x5fd02000||n!=8192||flags!=3)return 1;
 mapped=1;return 0;
}
static unsigned user8(uint64_t a,void *buf,unsigned n,unsigned write){
 if(!write&&a==0x5000ff10&&n==4){uint32_t pc=0x410000aa;memcpy(buf,&pc,4);return 0;}
 if(!mapped||a<0x5fd02000||a>=0x5fd04000||n>0x5fd04000-a)return 1;
 if(write&&deny_write&&!--deny_write)return 1;
 if(!write&&deny_read&&!--deny_read)return 1;
 if(write)memcpy(memory+(a-0x5fd02000),buf,n);
 else memcpy(buf,memory+(a-0x5fd02000),n);
 return 0;
}
static void finish8(unsigned code){terminated++;exit_code=code;}
static int app_context_current1410(private_space142 *current){return current==&space;}
"""
source+=portion(calls,'static unsigned pe32_error1410(', '#include "pe32_memory22.inc"')
source+=portion(fallback,'static unsigned exception_code1411(', 'static unsigned access_exception142(')
source+=exc.replace('#include <engine/winexception32_1410.h>',abi)
source+=portion(calls,'static uint32_t dispatch_pe321410(', ' if((uint32_t)frame->rax==X86_RESUME25')
source+=' return 0; /* Other syscalls outside host scope. */\n}\n'
tests=r"""
#define CHECK(x,msg) do { if(!(x)){puts(msg);return 1;} } while(0)
#define DIVIDE 0xc0000094u
static uint32_t get(unsigned offset){
 uint32_t u; memcpy(&u,memory+offset,4);return u;
}
static void put(unsigned offset,uint32_t u){memcpy(memory+offset,&u,4);}
static void respond(trap_frame *f,uint32_t disposition){
 put(8176,disposition);
 f->rip=0x40000fea;f->rsp=0x5fd03fec;f->rax=0x141000ff;
 f->rax=dispatch_pe321410(f);
}
int main(void){
 threads142[0]=(thread142){.low=0x5fef0000,.top=0x5ff00000,.committed_stack_low=0x5fef0000};
 threads142[1]=(thread142){.low=0x50000000,.top=0x50010000,.committed_stack_low=0x50001000};
 const trap_frame initial={.vector=0,.rip=0x41000036,.cs=0x3b,.ss=0x23,.rflags=0x703,.rsp=0x5000ff10,
  .rdi=101,.rsi=102,.rbx=103,.rdx=104,.rcx=105,.rax=106,.rbp=107};
 trap_frame f=initial;
 CHECK(!pe32_deliver_exception1410(&f,0)&&exception_code1411(&f,0)==DIVIDE&&!mapped,"unhandled");
 no_map=1;
 CHECK(!pe32_set_filter1410(0x41000010)&&space.compat_error[1]==8&&!space.compat_filter,"allocation failure");
 no_map=0;
 CHECK(!pe32_set_filter1410(0x41000010)&&mapped&&space.compat_filter==0x41000010,"install");
 CHECK(!pe32_set_filter1410(0x5fd02000)&&space.compat_error[1]==998&&space.compat_filter==0x41000010,"noncode");
 CHECK(pe32_set_filter1410(0x41000020)==0x41000010,"replace");
 for(unsigned i=1;i<=2;i++){
  deny_write=i;
  CHECK(!pe32_deliver_exception1410(&f,0)&&!space.compat_exception[1]&&f.rip==initial.rip,"packet failure");
 }
 CHECK(pe32_deliver_exception1410(&f,0)&&space.compat_exception[1]==(UINT64_C(0x100000000)|DIVIDE),"delivery");
 CHECK(f.rip==0x41000020&&f.rsp==0x5fd03fec&&get(8172)==0x40000fe0&&get(8176)==0x5fd02000,"callback");
 CHECK(f.rflags==0x203,"callback flags");
 CHECK(get(0)==0x5fd02008&&get(4)==0x5fd02058&&get(8)==DIVIDE&&get(20)==initial.rip&&!get(24),"record");
 const unsigned c=88;
 CHECK(get(c)==0x10007&&get(c+144)==0x43&&get(c+188)==0x3b&&get(c+200)==0x23,"segments");
 CHECK(get(c+184)==initial.rip&&get(c+196)==initial.rsp&&get(c+192)==initial.rflags,"context");
 for(unsigned i=0;i<7;i++)CHECK(get(c+156+i*4)==101+i,"capture");
 CHECK(!pe32_deliver_exception1410(&f,0)&&get(20)==initial.rip,"nested");
 for(unsigned i=0;i<7;i++)put(c+156+i*4,301+i);
 put(c+184,0x41000038);put(c+196,0x5000ff50);put(c+192,UINT32_MAX);
 respond(&f,UINT32_MAX);
 CHECK(!terminated&&!space.compat_exception[1]&&f.rip==0x41000038&&f.rsp==0x5000ff50,"resume");
 CHECK(f.rax==306&&f.rdi==301&&f.rsi==302&&f.rbx==303&&f.rdx==304&&f.rcx==305&&f.rbp==307,"registers");
 CHECK(f.rflags==0xad7,"flags");
 for(unsigned i=0;i<18;i++){
  f=initial;space.compat_exception[1]=0;terminated=0;exit_code=0;
  CHECK(pe32_deliver_exception1410(&f,0),"redelivery");
  switch(i){
  case 2:put(c+184,0x5fd02000);break;
  case 3:put(c+196,0x5feff010);break;
  case 4:put(c+196,0x50010004);break;
  case 5:put(c+196,0x4ffffffc);break;
  case 6:put(c+188,0);break;
  case 7:put(c+200,0);break;
  case 8:put(c,0);break;
  case 9:deny_read=1;break;
  case 10:put(c+144,0);break;
  case 11:put(c+196,0x50010000);break;
  case 12:put(c+196,0x50000010);break; case 17:put(c+196,0x50004000);break;
  case 13:deny_read=2;break;
  case 14:put(c+140,1);break;
  case 15:put(c+148,1);break;
  case 16:put(c+152,1);break;
  }
  respond(&f,i<2?i:UINT32_MAX);
  CHECK(terminated==1&&exit_code==(i==9?0xc0000005u:DIVIDE),"refusal");
 }
 deny_read=0;space.compat_exception[1]=0;terminated=0;
 respond(&f,UINT32_MAX);
 CHECK(terminated==1&&exit_code==0xc000001du,"no frame");
 for(unsigned flags=0;flags<=1;flags++){
  terminated=0;exit_code=0;f=initial;
  uint32_t args[4]={0x91234567,flags,2,0x5fd02400};
  put(1024,73);put(1028,95);
  pe32_raise36(&f,args);
  CHECK(!terminated&&get(8)==0x81234567&&get(12)==flags&&get(24)==2&&get(28)==73&&get(32)==95,"software record");
  CHECK(get(20)==0x410000aa&&get(c+184)==0x410000aa&&get(c+196)==0x5000ff24,"caller");
  put(12,0); /* A changed user packet cannot permit continuation. */
  respond(&f,UINT32_MAX);
  CHECK(flags?(terminated&&exit_code==0x81234567):(!terminated&&f.rip==0x410000aa),"software disposition");
 }
 space.compat_exception[1]=0;terminated=0;exit_code=0;f=initial;
 pe32_throw36(&f,(uint32_t[]){0x5000ff80,0x41000110});
 CHECK(!terminated&&get(8)==0xe06d7363&&get(12)==1&&get(24)==3&&get(28)==0x19930520&&
       get(32)==0x5000ff80&&get(36)==0x41000110&&get(c+196)==0x5000ff1c,"throw");
 put(12,0);respond(&f,UINT32_MAX);
 CHECK(terminated&&exit_code==0xe06d7363,"throw refused continuation");
 space.compat_exception[1]=0;terminated=0;exit_code=0;f=initial;
 pe32_throw36(&f,(uint32_t[]){0x5000ff80,0});
 CHECK(terminated&&exit_code==0xc0000005,"missing metadata");
 terminated=0;exit_code=0;f=initial;
 pe32_throw36(&f,(uint32_t[]){0,0});
 CHECK(terminated&&exit_code==0xc0000026,"no catch");
 threads142[1].teb=0x5fd02400;
 put(1024,0x5000ff80);
 f=initial;
 CHECK(pe32_deliver_exception1410(&f,0)&&f.rip==0x40001010&&get(8180)==0x41000020,"registered");
 space.compat_exception[1]=0;f=initial;put(1024,UINT32_MAX);
 CHECK(pe32_deliver_exception1410(&f,0)&&f.rip==0x41000020,"empty chain");
 CHECK(pe32_set_filter1410(0)==0x41000020&&!space.compat_filter&&!other.compat_filter,"remove");
 puts("matched");return 0;
}
"""

mutants=[
 ("registered","chain?PE32_SEH36+16","chain?PE32_SEH36+8"),
 ("empty chain","head!=UINT32_MAX&&head!=0","teb&&head!=0"),
 ("throw","0x19930520u,args[0],args[1]","0x19930520u,args[1],args[0]"),
 ("throw","frame->rsp+=12","frame->rsp+=8"),
 ("missing metadata","!user_access142(args[1],16,1)","0"),
 ("no catch","if(!args[0]&&!args[1])","if(0)"),
 ("caller","frame->rsp+=20","frame->rsp+=16"),
 ("software record","record.count*4","record.count*2"),
 ("software disposition","(pending>>32)>1||",""),
 ("unhandled","frame->vector==0?0xc0000094u","frame->vector==0?0xc0000001u"),
 ("delivery","case 0:return 0xc0000094u","case 0:return 0xc0000001u"),
 ("segments",".fs=0x43",".fs=0"),
 ("callback","8192-20","8192-16"),
 ("capture",".edi=(uint32_t)frame->rdi",".edi=(uint32_t)frame->rsi"),
 ("nested","||space->compat_exception[current142]",""),
 ("resume","frame->rip=saved.eip","frame->rip=saved.eip+1"),
 ("registers","return saved.eax;","return saved.ebx;"),
 ("flags","saved.eflags&0x8d5u","saved.eflags"),
 ("refusal","saved.fs!=0x43||",""),
 ("refusal","saved.esp<thread->committed_stack_low","saved.esp<thread->low"),
 ("refusal","saved.esp>=thread->top","saved.esp>thread->top"),
 ("refusal","!user_access142(saved.esp,1,2)","!user_access142(saved.esp+1,1,2)"),
 ("refusal","disposition!=UINT32_MAX","disposition==1"),
 ("refusal","!pe32_executable1410(saved.eip)||",""),
 ("resume","const thread142 *thread=threads142+current142;\n win_context","const thread142 *thread=threads142;\n win_context"),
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
print("Checked no filter, divide status, callback stack and record, nested refusal, modified resume, 18 refusals and missing frame.")
print("Traps, process state, callback, mappings, exit and log sink simulated. No guest executed.")
