"""Run from X22 source root with Python 3 and clang.
Compiles production PE32 functions with simulated page tables, physical memory,
file storage and console. Privileged invalidation instructions are omitted.
This does not execute a guest or exercise a real disk or TLB.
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
mem=read('kernel/windows8/pe32_memory22.inc')
header=read('include/engine/windows8.h')
prefix=r"""
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define ENGINE_M14
"""
prefix+=portion(header,'#define W8_BASE ','#define W8_MAILBOX')
prefix+='\n'.join(line for line in header.splitlines() if line.startswith(('#define W8_HEAP ','#define W8_PE_ARENA_BASE ','#define W8_PE_ARENA_BYTES ','#define W8_MDL_MAX_BYTES1413 ')))+'\n'
prefix+=portion(api,'#define PE32_THUNKS1410','enum {')
prefix+=portion(proc,'#define NX ','#define OWN8').replace('#include <engine/winmap146.h>','')
prefix+=r"""
static uint64_t pages[131072];
static _Alignas(4096) uint8_t pool[64][4096];
static unsigned used[64],virtual_pages141,lazy_faults141,active_space142;
static uint64_t *pte8(uint64_t va,unsigned create){
 (void)create;
 if(!w8_user_range1410(1,va,1))return NULL;
 return &pages[(va-W8_X86_BASE)/4096];
}
static uint64_t allocate8(void){
 for(unsigned i=0;i<64;i++)if(!used[i]){
  used[i]=1;memset(pool[i],0,4096);return (uintptr_t)pool[i];
 }
 return 0;
}
static void free_owned8(uint64_t page){
 for(unsigned i=0;i<64;i++)if(used[i]&&page==(uintptr_t)pool[i]){used[i]=0;return;}
 __builtin_trap();
}
static void usage_failure(const char *msg){(void)msg;}
"""
files=r"""
static unsigned file_calls,position,printed;
static uint8_t io8[4096],disk[16384];
static void output8(const char *s,unsigned n){(void)s;printed+=n;}
static int file_handle143(unsigned h){return h==9?0:-1;}
static int64_t io(unsigned file,uint32_t va,unsigned n,unsigned read){
 ++file_calls;
 if(file||n>sizeof(disk)-position)return -87;
 if(user8(va,disk+position,n,read))return -998;
 position+=n;return n;
}
static int64_t file_write143(unsigned file,uint32_t va,unsigned n){return io(file,va,n,0);}
static int64_t file_read143(unsigned file,uint32_t va,unsigned n){return io(file,va,n,1);}
"""
prefix+=r"""
typedef struct {
 unsigned compat_error[1],compat_x86,resident_pages,commit_pages,peak_resident_pages,peak_commit_pages;
 uint16_t *compat_regions22;
 unsigned compat_image36,compat_size36;
 struct crt_slab36 *crt36[32];
} private_space142;
static unsigned current142;
static private_space142 space={.compat_x86=1},*spaces142[]={&space};
"""
source=(prefix+portion(proc,'static unsigned user_range8(','static void free_owned8(')+
        portion(proc,'static void account_memory1411(','static unsigned string8(')+files+
        portion(calls,'static unsigned pe32_error1410(', '#include "pe32_memory22.inc"')+mem+
        portion(calls,'static uint32_t pe32_write1410(', 'static uint32_t pe32_create_file1410(')+
        portion(calls,'static uint32_t pe32_read1410(', 'static uint32_t pe32_registry1410('))
source=source.replace('__asm__ volatile("invlpg (%0)"::"r"(va):"memory");','')
source+=read('kernel/windows8/pe32_heap36.inc')
tests=r"""
#define CHECK(x,msg) do { if(!(x)){puts(msg);return 1;} } while(0)
#define alloc(n,p) pe32_alloc22((uint32_t[]){0,n,0x3000,p})
#define release(p) pe32_free22((uint32_t[]){p,0,0x8000})
int main(void){
 CHECK(!alloc(0,4)&&space.compat_error[0]==87,"zero size");
 CHECK(!alloc(1,64)&&space.compat_error[0]==87,"protection");
 CHECK(!alloc(UINT32_MAX,4)&&space.compat_error[0]==8,"overflow");
 CHECK(!release(PE32_STACK1410)&&space.compat_error[0]==487,"foreign");
 CHECK(pe32_fdiv36()==0,"host FDIV");
 CHECK(mapping_limit141(PE32_ARENA22,1)==134217728&&
       mapping_limit141(PE32_END36-65536,1)==65536,"arena bounds");
 space.compat_x86=0;
 CHECK(pe32_fdiv36()==0,"host FDIV");
 CHECK(mapping_limit141(PE32_ARENA22,1)==33554432,"ABI scope");
 space.compat_x86=1;
 CHECK(!map8(PE32_TEB1410,4096,3),"fixture");
 uint32_t output=PE32_TEB1410;
 uint32_t a=alloc(65537,4),b=alloc(4097,2);
 CHECK(a&&!(a&65535)&&b>=a+131072&&b<0x60000000,"placement");
 CHECK(user_access142(a,69632,3)&&!user_access142(a,69633,1)&&!user_access142(a,1,4),"rounding");
 CHECK(user_access142(b,8192,1)&&!user_access142(b,1,2),"readonly");
 CHECK(!release(a+1)&&space.compat_error[0]==487,"alignment");
 CHECK(!release(a+65536)&&space.compat_error[0]==487,"interior");
 CHECK(!pe32_free22((uint32_t[]){a,1,0x8000})&&space.compat_error[0]==87,"size");
 CHECK(!pe32_free22((uint32_t[]){a,0,0x4000})&&space.compat_error[0]==87,"mode");
 CHECK(!alloc(64*4096,4)&&space.compat_error[0]==8&&virtual_pages141==20,"oom");
 uint8_t bytes[8192],out[8192]={0};
 for(unsigned i=0;i<8192;i++)bytes[i]=(i*199+127)>>3;
 CHECK(!user8(a+19,bytes,8192,1),"seed");
 uint32_t args[]={9,a+19,8192,output,0},done;
 CHECK(pe32_write1410(args)&&position==8192&&!memcmp(disk,bytes,8192)&&!user8(output,&done,4,0)&&done==8192,"write");
 position=0;args[1]=a+19000;
 CHECK(pe32_read1410(args)&&position==8192&&!user8(args[1],out,8192,0)&&!memcmp(bytes,out,8192)&&!user8(output,&done,4,0)&&done==8192,"read");
 position=file_calls=0;
 args[1]=a+69632-8191;
 CHECK(!pe32_write1410(args)&&space.compat_error[0]==998&&!file_calls&&!position&&!user8(output,&done,4,0)&&!done,"invalid write");
 CHECK(!pe32_read1410(args)&&space.compat_error[0]==998&&!file_calls&&!position,"invalid read");
 args[0]=2;
 CHECK(!pe32_write1410(args)&&space.compat_error[0]==998&&!printed,"console");
 args[0]=9;args[1]=b;
 CHECK(!pe32_read1410(args)&&space.compat_error[0]==998&&!file_calls,"destination");
 CHECK(pe32_write1410(args)&&position==8192,"source");
 position=file_calls=0;args[1]=a;args[3]=b;
 CHECK(!pe32_read1410(args)&&space.compat_error[0]==998&&!file_calls,"count");
 uint16_t sentinel=0xd123,observed=0;
 args[3]=output+4094;
 CHECK(!user8(args[3],&sentinel,2,1),"seed count");
 CHECK(!pe32_read1410(args)&&space.compat_error[0]==998&&!file_calls&&!user8(args[3],&observed,2,0)&&observed==sentinel,"split read count");
 CHECK(!pe32_write1410(args)&&space.compat_error[0]==998&&!file_calls&&!user8(args[3],&observed,2,0)&&observed==sentinel,"split write count");
 CHECK(release(a)&&!user_access142(a,1,1)&&!user_access142(a+69631,1,1)&&user_access142(b,1,1),"release");
 CHECK(!release(a)&&space.compat_error[0]==487,"twice");
 CHECK(virtual_pages141==3&&space.resident_pages==3&&space.commit_pages==3,"accounting");
 CHECK(release(b),"release neighbor");
 for(unsigned i=1;i<=128;i++){
  unsigned n=1+((i*2654435761u)%125000);
  uint32_t p=alloc(n,4);
  CHECK(p==a&&user_access142(p,n,3)&&!user_access142(p,((n+4095)&~4095u)+1,1),"reuse");
  CHECK(release(p)&&virtual_pages141==1,"repeat");
 }
 uint32_t small[257];
 unsigned start=virtual_pages141;
 crt_free36(0);
 CHECK(!crt_malloc36(UINT32_MAX)&&virtual_pages141==start,"CRT overflow");
 for(unsigned i=0;i<257;++i){
  small[i]=crt_malloc36(i%17);
  CHECK(small[i]&&!(small[i]&15)&&(!i||small[i]!=small[i-1]),"CRT allocation");
  CHECK(!user8(small[i],&i,4,1),"CRT backing");
 }
 CHECK(virtual_pages141==start+2,"CRT packing");
 for(unsigned i=0;i<257;++i){
  unsigned got=0;
  CHECK(!user8(small[i],&got,4,0)&&got==i,"CRT contents");
 }
 space.compat_error[0]=0;
 crt_free36(small[4]+1);
 CHECK(space.compat_error[0]==487&&crt_owner36(small[4])->live==256,"CRT interior");
 crt_free36(small[4]);
 space.compat_error[0]=0;crt_free36(small[4]);
 CHECK(space.compat_error[0]==487&&crt_owner36(small[4])->live==255,"CRT double release");
 small[4]=crt_malloc36(16);
 CHECK(small[4]==small[0]+64,"CRT hole");
 for(unsigned i=0;i<257;++i)crt_free36(small[(i*71)%257]);
 CHECK(virtual_pages141==start&&!crt_owner36(small[0]),"CRT reclaim");
 uint32_t direct=alloc(4096,4);
 space.compat_error[0]=0;crt_free36(direct);
 CHECK(space.compat_error[0]==487&&release(direct),"CRT foreign");
 uint32_t big=crt_malloc36(69633);
 CHECK(big&&user_access142(big,69633,3),"CRT multi");
 crt_free36(big);
 CHECK(!user_access142(big,1,1)&&virtual_pages141==start,"CRT multi release");
 CHECK(!local_free36(0),"Local NULL");
 CHECK(!local_alloc36(2,32)&&space.compat_error[0]==50,"Local flags");
 uint32_t first=local_alloc36(0,32),neighbor=local_alloc36(0,32),cptr=crt_malloc36(32);
 CHECK(first&&neighbor&&cptr&&virtual_pages141==start+2,"Local classes");
 CHECK(!user8(first,bytes,32,1)&&!user8(neighbor,bytes+64,32,1),"Local seed");
 CHECK(local_free36(cptr)==cptr&&space.compat_error[0]==6,"Local foreign");
 crt_free36(first);
 CHECK(space.compat_error[0]==487&&user_access142(first,32,3),"CRT rejects local");
 CHECK(local_free36(first+1)==first+1&&space.compat_error[0]==6,"Local interior");
 CHECK(!local_free36(first)&&local_free36(first)==first&&space.compat_error[0]==6,"Local stale");
 uint32_t recycled=local_alloc36(0x40,32);
 CHECK(recycled==first&&!user8(recycled,out,32,0)&&!memcmp(out,(uint8_t[32]){0},32),"Local zeros");
 CHECK(!user8(neighbor,out,32,0)&&!memcmp(out,bytes+64,32),"Local neighbor");
 crt_free36(cptr);
 CHECK(!local_free36(recycled)&&!local_free36(neighbor)&&virtual_pages141==start,"Local reclaim");
 puts("matched");return 0;
}
"""
mutants=[
 ("arena bounds","return PE32_END36-start;","return 32u*1024u*1024u;"),
 ("ABI scope","spaces142[active_space142]->compat_x86)return PE32_END36-start;","1)return PE32_END36-start;"),
 ("Local flags","if(flags&~0x40u)","if(flags&~0x42u)"),
 ("Local classes","s->local!=local||s->stride","s->stride"),
 ("Local foreign","!s||s->local!=local||offset","!s||local>1||offset"),
 ("Local zeros","if(flags&0x40u){","if(flags&0x80u){"),
 ("Local foreign","pe32_error1410(6,address)","pe32_error1410(6,0)"),
 ("CRT interior","||offset%s->stride",""),
 ("CRT double release","if(!(s->used[n/64]&bit))","if(0)"),
 ("CRT reclaim","if(s->live==1){","if(0){"),

 ("overflow","((uint64_t)args[1]+4095)","(args[1]+4095)"),
 ("readonly","args[3]==4?3:1","3"),
 ("alignment","(base&65535)","0"),
 ("size","if(args[1]||args[2]!=0x8000)","if(args[2]!=0x8000)"),
 ("mode","args[2]!=0x8000","0"),
 ("invalid write","user_access142(args[1],args[2],1)","user_access142(args[1],1,1)"),
 ("invalid read","user_access142(args[1],args[2],2)","user_access142(args[1],1,2)"),
 ("destination","user_access142(args[1],args[2],2)","user_access142(args[1],args[2],1)"),
 ("reuse","regions[slot]=0;",""),
 ("accounting","virtual_pages141-=pages;",""),
 ("release","*p=0;\n  \n  free_owned8(physical);","free_owned8(physical);"),
]
for operation in ['read','write']:
    start='static uint32_t pe32_'+operation+'1410('
    check='if(!user_access142(output,sizeof(done),2))return pe32_error1410(998,0);'
    if check not in source[source.index(start):]: continue
    block=portion(source,start,check)+check
    mutants.append(('split '+operation+' count',block,block.replace(check,'')))
with tempfile.TemporaryDirectory() as tmp:
    d=Path(tmp)
    for i,(wanted,old,new) in enumerate([("matched",None,None)]+mutants):
        (d/"host.c").write_text((replace(source,old,new) if old else source)+tests)
        subprocess.run(["clang","-Wall","-Wextra","-Werror","-O2","host.c","-o",f"trial{i}.exe"],cwd=d,check=True)
        result=subprocess.run([str(d/f"trial{i}.exe")],cwd=d,text=True,capture_output=True,timeout=10)
        if result.returncode!=int(bool(i)) or result.stdout.strip()!=wanted:
            raise RuntimeError((i,wanted,result))
        print("detected" if i else "production",i,wanted,repr(old.splitlines()[-1]) if old else "")
if len(mutants)!=23: raise ValueError("Missing output check")
print("128 reuse rounds; checked page rights, accounting, allocation failure, file bytes, counts and zero I/O on invalid ranges.")
print("Physical pages, page tables, files and console simulated. No guest or real TLB exercised.")



