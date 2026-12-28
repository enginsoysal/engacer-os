"""Run from X28 repository root using Python 3 and Clang.
Compiles the production anonymous-pipe path and i386 adapter. Simulates
memory, thread storage, allocator and context switch. No live guest here.
"""
from pathlib import Path
import tempfile, hashlib, subprocess

def read(path):
    data=Path(path).read_bytes()
    print(path,hashlib.sha256(data).hexdigest())
    return data.decode().replace('\r\n','\n')

def extract(text,start,end):
    return text[text.index(start):text.index(end,text.index(start))]

source=r"""
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <setjmp.h>
#define SPACES142 3
#define THREADS142 1
#define T147_PIPE 7
#define T142_READY 1
#define NORETURN _Noreturn
typedef uint64_t HANDLE;
typedef struct {uint64_t rip;} trap_frame;
typedef struct {unsigned state,wait_count;uint64_t address;} thread142;
typedef struct {thread142 threads[1];unsigned compat_error[1];} process;
typedef struct {unsigned inherit147,startup_flags147; uint64_t std_handles147[3];} w8_process_request;
static process proc[3],*spaces142[3]={proc,proc+1,proc+2};
static unsigned current142,active_space142,w8_active,pipe_resident147;
static trap_frame context8,frame={88};
#define threads142 (spaces142[active_space142]->threads)
#define ERR (spaces142[active_space142]->compat_error[0])
static uint8_t io8[4096],mem[3][65536];
#define RAM mem[active_space142]
static int user_range8(uint64_t a,unsigned n){return a>0&&a<65536&&n<=65536-a;}
static int user_access142(uint64_t a,unsigned n,unsigned flags){return user_range8(a,n);}
static int user8(uint64_t a,void *p,unsigned n,unsigned out){
 if(!user_range8(a,n))return 1;
 if(out)memcpy(RAM+a,p,n);else memcpy(p,RAM+a,n);
 return 0;
}
static void page_free(uint64_t p){free((void*)(uintptr_t)p);}
static uint64_t page_alloc(void){return (uintptr_t)malloc(4096);}
static void group_peak142(void){}
static jmp_buf saved;
static NORETURN void w8_escape(void){longjmp(saved,1);}
static int64_t operate_sync142(uint64_t a,uint64_t b,uint64_t c,uint64_t d){abort();}
"""
source+=read('include/engine/winpipe147.h')
source+=extract(read('kernel/windows8/pe32_apis1410.inc'),'enum {','static unsigned pe32_string25')
for filename,start in [('user/windows8/pipe147.inc','static unsigned pipe_handle147('),('user/windows8/api.c','static unsigned usb_file_handle1413(')]:
    source+=extract(read(filename),start,'\n')+'\n'
named=r"""
static int64_t named_pipe_open1411(unsigned o,uint64_t a){abort();}
static int64_t named_pipe_io1411(pipe_cap147 *p,unsigned o,uint64_t a,uint64_t b,trap_frame*f){abort();}
"""
source+=read('kernel/windows8/pipe147.inc').replace('#include <engine/winpipe147.h>','').replace('#include "named-pipe1411.inc"',named)
gate=read('kernel/windows8/pe32_calls1410.inc')
source+=extract(gate,'static unsigned pe32_error1410(', '#include "pe32_memory22.inc"')
source+=read('kernel/windows8/pe32_pipe28.inc')
source+='static w8_process_request input8;\n'
source+='static uint32_t call(trap_frame *frame,unsigned api,const uint32_t *args){\n'
source+=extract(gate,' if(api==X86_PIPE28',' if(api==X86_CREATE_PROCESS27||')
source+=extract(gate,' if(api==X86_START_A36',' if(api==X86_SELF36)')
source+='return 888;}\n'
source+='static uint32_t startup(const uint32_t *a,uint32_t *startup,w8_process_request *out){\n'
source+=extract(read('kernel/windows8/pe32_process27.inc'),' if(a[2]||a[3]',' unsigned error=process_text36')
source+='*out=request;return 1;}\n'
checks=r"""
#define CHECK(exp,message) do{if(!(exp)){puts(message);return 1;}}while(0)
#define CALL(op,...) call(&frame,op,(uint32_t[10]){__VA_ARGS__})
#define SYS(op,h,p,n) pipe_call147(op,h,p,n,&frame)
static uint32_t word(unsigned a){uint32_t w;memcpy(&w,RAM+a,4);return w;}
static int park_read(uint64_t reader){
 if(!setjmp(saved)){SYS(WPIPE_READ147,reader,3000,10);return 0;}
 return threads142->state==T147_PIPE&&context8.rip==86;
}
int main(void){
 memset(RAM+3996,0xab,76);
 CALL(X86_START_W36,4000);
 CHECK(word(4000)==68&&word(4044)==0&&word(4056)==1&&word(4060)==2&&word(4064)==3&&word(3996)==0xabababab&&word(4068)==0xabababab,"default startup");
 CHECK(!strcmp(pe32_kernel1410[X86_PIPE28].name,"CreatePipe")&&pe32_kernel1410[X86_PIPE28].arguments==4,"ABI");
 CHECK(CALL(X86_CLOSE_HANDLE1410,0x80000040)==888&&CALL(X86_READ1410,0x10000011)==888,"other handles");
 wpipe_pair147 pair={.inherit=1};
 memcpy(RAM+32,&pair,sizeof(pair));
 CHECK(!SYS(WPIPE_CREATE147,32,0,0),"create");
 memcpy(&pair,RAM+32,sizeof(pair));
 CHECK(pipe_handle147(pair.read)&&!usb_file_handle1413(pair.write),"usb overlap");
 uint32_t r=pair.read,w=pair.write;
 CHECK((r>>30)==3&&(w>>30)==3&&(WPIPE_TAG147|r)==pair.read,"tag");
 CHECK(CALL(X86_SET_FLAGS28,w,1,0)==1&&CALL(X86_GET_FLAGS28,w,20)==1&&!word(20),"flags");
 CHECK(CALL(X86_GET_FLAGS28,r,20)==1&&word(20)==1,"read inheritable");
 w8_process_request req={0};
 CHECK(!pipe_inherit147(0,2,&req)&&!pipe_find147(2,pair.read),"no inheritance");
 req.inherit147=1;req.startup_flags147=256;req.std_handles147[0]=pair.read;
 req.std_handles147[1]=pair.write;
 CHECK(pipe_inherit147(0,2,&req)==6,"ungranted stdout");
 active_space142=2;pipe_release147();active_space142=0;
 req.std_handles147[1]=2;
 CHECK(!pipe_inherit147(0,1,&req)&&pipe_find147(1,pair.read),"inherit");
 CHECK(!pipe_find147(1,pair.write),"write not inherited");
 CHECK(!pipe_close147(0,pair.read),"drop parent read end");
 active_space142=1;
 CHECK(CALL(X86_WRITE1410,r,4096,7,80,0)==0&&ERR==5&&!word(80),"direction");
 CHECK(CALL(X86_WRITE1410,w,4096,7,80,0)==0&&ERR==6&&!word(80),"denied writer");
 CHECK(CALL(X86_READ1410,r,65535,2,80,0)==0&&ERR==998,"buffer");
 active_space142=0;
 uint32_t x=0x6abcea51u;
 for(unsigned i=0;i<19001;i++){x^=x<<13;x^=x>>17;x^=x<<5;RAM[4096+i]=(uint8_t)x;}
 unsigned sent=0,got=0;
 while(got<19001){
  if(sent<19001){
   unsigned n=19001-sent;
   int64_t count=SYS(WPIPE_WRITE147,pair.write,4096+sent,n>3001?3001:n);
   CHECK(count>0&&count<=3001,"write");
   sent+=count;
  }
  active_space142=1;
  CHECK(CALL(X86_READ1410,r,4096+got,991,80,0)==1&&word(80)>0&&word(80)<=991,"read");
  got+=word(80);active_space142=0;
 }
 CHECK(sent==19001&&!memcmp(mem[0]+4096,mem[1]+4096,19001),"bytes");
 active_space142=1;
 CHECK(CALL(X86_CLOSE_HANDLE1410,r)==1,"close");
 CHECK(CALL(X86_READ1410,r,200,1,80,0)==0&&ERR==6&&!word(80),"closed");
 active_space142=0;
 CHECK(SYS(WPIPE_WRITE147,pair.write,4096,10)==-109,"broken write");
 pipe_release147();
 CHECK(!pipe_resident147,"free");
 active_space142=1;
 uint32_t security[]={12,0,1};
 memcpy(RAM+40,security,12);
 CHECK(CALL(X86_PIPE28,100,104,40,0)==1,"creator");
 uint32_t reader=word(100),writer=word(104);
 CHECK(reader!=r&&(reader&31)==(r&31),"reuse slot");
 CHECK(CALL(X86_GET_FLAGS28,r,20)==0&&ERR==6,"old generation");
 CHECK(CALL(X86_SET_FLAGS28,reader,1,0)==1,"private input");
 uint32_t a[10]={0},start[17]={0};
 a[4]=1;start[11]=256;start[14]=1;start[15]=writer;start[16]=writer;
 CHECK(startup(a,start,&req)==1&&req.inherit147==1&&req.std_handles147[1]==(WPIPE_TAG147|writer),"reverse startup");
 input8=req;memset(RAM+3996,0xab,76);
 CALL(X86_START_A36,4000);
 CHECK(word(4044)==256&&word(4060)==writer&&word(4068)==0xabababab,"passed startup");
 CHECK(!pipe_inherit147(1,2,&req)&&!pipe_find147(2,WPIPE_TAG147|reader),"reverse inherit");
 CHECK(CALL(X86_CLOSE_HANDLE1410,writer)==1,"drop writer");
 CHECK(park_read(WPIPE_TAG147|reader),"park");
 active_space142=2;
 memset(RAM+80,1,4);
 CHECK(!CALL(X86_READ1410,reader,300,8,80,0)&&ERR==6&&word(80)==0,"denied reader");
 memcpy(RAM+500,"0123456789",10);
 CHECK(CALL(X86_WRITE1410,writer,500,10,80,0)==1&&word(80)==10,"x86 write");
 active_space142=1;
 CHECK(threads142->state==T142_READY&&pipe_wakes147==1,"data wake");
 CHECK(SYS(WPIPE_READ147,WPIPE_TAG147|reader,3000,10)==10&&!memcmp(RAM+3000,"0123456789",10),"echo");
 CHECK(park_read(WPIPE_TAG147|reader),"wait exit");
 active_space142=2;pipe_release147();
 active_space142=1;
 CHECK(threads142->state==T142_READY&&pipe_wakes147==2,"wake on exit");
 CHECK(!CALL(X86_READ1410,reader,300,8,80,0)&&ERR==109&&!word(80),"eof");
 pipe_release147();
 CHECK(!pipe_resident147&&pipe_waits147==2,"final cleanup");
 pipe_generation147=0x1fffffe;
 CHECK(!CALL(X86_PIPE28,100,104,0,0)&&ERR==8&&!pipe_resident147,"no wrap");
 puts("matched");return 0;
}
"""
mutations=[
 ("default startup","uint32_t startup[17]={sizeof(startup)}","uint32_t startup[17]={64}"),
 ("passed startup","startup[11]=input8.startup_flags147","startup[11]=0"),
 ("passed startup","(uint32_t)input8.std_handles147[i]","(uint32_t)input8.std_handles147[0]"),
 ("ABI",'{"CreatePipe",4','{"CreatePipe",2'),
 ("other handles",'(args[0]>>30)==3','(args[0]>>30)!=2'),
 ("usb overlap",'0x1049000000000000','0x5049000000000000'),
 ("tag",'0xc0000000','0x80000000'),
 ("flags",'cap->inherit=(cap->inherit','cap->inherit=1|(cap->inherit'),
 ("read inheritable",'flags=(uint32_t)r','flags=0'),
 ("no inheritance",'if(request->inherit147&&pipe_processes147[caller])','if(pipe_processes147[caller])'),
 ("ungranted stdout",'&&parent->caps[i].inherit&&','&&'),
 ("inherit",'child->caps[i]=*c;','child->caps[i]=*c;child->caps[i].handle=0;'),
 ("direction",'if(cap->kind!=required||!(cap->access&required))return -5;','if(cap->kind!=required||!(cap->access&required))return -6;'),
 ("denied writer",'if(!cap)return -6;','if(!cap)return 0;'),
 ("buffer",'write?1:2))return pe32_error1410(998,0);','write?1:2))return pe32_error1410(87,0);'),
 ("bytes",'o->data+at,io8,first','o->data+at,io8,first-1'),
 ("closed",'if(!cap)return -6;','if(!cap)return operation==WPIPE_READ147?0:-6;'),
 ("broken write",'if(!o->readers)return -109;','if(!o->readers)return 0;'),
 ("free",'--pipe_resident147;', '++pipe_resident147;'),
 ("creator",'if(security[0]!=12','if(security[0]!=16'),
 ("old generation",'c->handle==handle&&c->object', 'c->handle&&c->object'),
 ("reverse startup",'request.inherit147=!!a[4]','request.inherit147=0'),
 ("park",'context8.rip-=2','context8.rip-=1'),
 ("closed",'if(user8(a[3],&done,4,1))','if(0&&user8(a[3],&done,4,1))'),
 ("read",'done=(uint32_t)r;', 'done=(uint32_t)r+1;'),
 ("data wake",'t->state=T142_READY;', 't->state=T147_PIPE;'),
 ("wake on exit",'o->count||!o->writers','o->count'),
 ("eof",'if(!o->writers)return -109;', 'if(!o->writers)return 0;'),
 ("no wrap",'pipe_generation147==0x1ffffffu','0')
]
with tempfile.TemporaryDirectory() as tmp:
    d=Path(tmp)
    for i,(wanted,old,new) in enumerate([("matched",None,None)]+mutations):
        if old and source.count(old)!=1:
            raise ValueError((old,source.count(old)))
        (d/"host.c").write_text((source.replace(old,new) if old else source)+checks,encoding="utf-8")
        exe=f"test{i}.exe"
        subprocess.run(["clang","-D_CRT_SECURE_NO_WARNINGS","-std=c11","-Werror","-O1","host.c","-o",exe],cwd=d,check=True)
        result=subprocess.run([str(d/exe)],cwd=d,text=True,capture_output=True,timeout=10)
        if result.returncode!=int(bool(i)) or result.stdout.strip()!=wanted:
            raise RuntimeError((i,wanted,result))
        print("detected" if i else "production",i,wanted,repr(old),flush=True)
print("Compiled production anonymous-pipe operations and i386 adapter. Simulated pages, thread storage, user transfers, context switch and memory. No named-pipe operations, hardware, process launch or guest execution.")
