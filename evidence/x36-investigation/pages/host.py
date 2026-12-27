"""X36.1. From source checkout run python host.py with clang.
Production i386 allocator, access/copy and protection routines. Simulated
page tables, physical memory, admitted image data ranges and current task.
Privileged invalidations recorded rather than issued. No guest execution.
"""
from pathlib import Path
import tempfile, hashlib, subprocess, re

def read(name):
    p=Path(name)
    print(p.as_posix(),hashlib.sha256(p.read_bytes()).hexdigest())
    return p.read_text(encoding="utf-8")

def part(s,a,b):
    return s[s.index(a):s.index(b,s.index(a))]

k=Path('kernel/windows8')
proc=read(k/'process.c')
calls=read(k/'pe32_calls1410.inc')
api=read(k/'pe32_apis1410.inc')
memory=read(k/'pe32_memory22.inc')
protect=read(k/'pe32_protect36.inc')
read("include/engine/windows8.h")
read("include/engine/winmap146.h")
src=r"""
#define ENGINE_M14
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <engine/windows8.h>
"""
src+=part(proc,'#define NX ','#define OWN8')
src+=part(api,'#define PE32_THUNKS1410','enum {')
src+=r"""
typedef struct {
 unsigned compat_error[2],compat_x86,resident_pages,commit_pages,peak_resident_pages,peak_commit_pages;
 uint16_t *compat_regions22;
 struct {uint32_t start,end;} compat_data36[32];
} private_space142;
static private_space142 space={.compat_x86=1},*spaces142[]={&space};
static unsigned current142=1,active_space142,virtual_pages141,lazy_faults141;
static uint64_t table[131072],saved_table[131072];
static _Alignas(4096) uint8_t pool[96][4096],saved_pool[96][4096];
static unsigned used[96],invalidations;
static uint64_t *pte8(uint64_t a,unsigned create){
 if(!w8_user_range1410(1,a,1))return NULL;
 return table+((a-W8_X86_BASE)>>12);
}
static uint64_t allocate8(void){
 for(unsigned i=0;i<96;i++)if(!used[i]){
  used[i]=1;memset(pool[i],0,4096);return (uintptr_t)pool[i];
 }
 return 0;
}
static void free_owned8(uint64_t p){
 for(unsigned i=0;i<96;i++)if(used[i]&&p==(uintptr_t)pool[i]){used[i]=0;return;}
 abort();
}
static void usage_failure(const char *msg){abort();}
static void invalidate(uint64_t a){if(!pte8(a,0))abort();invalidations++;}
"""
src+=part(proc,'static unsigned user_range8(','static void free_owned8(')
src+=part(proc,'static void account_memory1411(','static unsigned string8(')
src+=part(calls,'static unsigned pe32_error1410(', '#include')
src+=memory+protect
src=src.replace('__asm__ volatile("invlpg (%0)"::"r"(va):"memory");','invalidate(va);')
if 'invlpg' in src:raise ValueError("unexpected privileged instruction")
tests=r"""
#define CHECK(x,msg) do{if(!(x)){puts(msg);return 1;}}while(0)
#define ERR space.compat_error[current142]
#define ALLOC(n,p) pe32_alloc22((uint32_t[]){0,n,0x3000,p})
#define RELEASE(p) pe32_free22((uint32_t[]){p,0,0x8000})
#define IMAGE 0x41000000u
#define DATA (IMAGE+8192u)
static unsigned perm(unsigned a){
 uint64_t e=*pte8(a,0);
 if((e&5)!=5)return 0;
 return e&NX?(e&2?4:2):(e&2?0x40:0x20);
}
static int deny(uint32_t a,uint32_t n,uint32_t mode,uint32_t out,unsigned error){
 ERR=0;invalidations=0;
 memcpy(saved_table,table,sizeof(table));memcpy(saved_pool,pool,sizeof(pool));
 unsigned before=virtual_pages141;
 return pe32_protect36((uint32_t[]){a,n,mode,out})==0&&ERR==error&&
        before==virtual_pages141&&!invalidations&&!memcmp(saved_table,table,sizeof(table))&&
        !memcmp(saved_pool,pool,sizeof(pool))&&!space.compat_error[0];
}
static int change(uint32_t a,uint32_t n,uint32_t mode,uint32_t out,uint32_t expected){
 unsigned value=0xdeadf00d;
 if(user8(out,&value,4,1))abort();
 memcpy(saved_table,table,sizeof(table));memcpy(saved_pool,pool,sizeof(pool));
 invalidations=0;
 uint32_t first=a&~4095u,last=(a+n-1)&~4095u;
 if(pe32_protect36((uint32_t[]){a,n,mode,out})!=1||user8(out,&value,4,0)||value!=expected)return 0;
 if(invalidations!=(last-first)/4096+1)return 0;
 for(unsigned p=first;p<=last;p+=4096){
  if(perm(p)!=mode||!user_access142(p,4096,1)||
     !!user_access142(p,4096,2)!=(mode==4)||!!user_access142(p,4096,4)!=(mode==0x20))return 0;
  unsigned i=(p-W8_X86_BASE)>>12;
  saved_table[i]=(saved_table[i]&~(NX|2))|(mode==4?NX|2:mode==2?NX:0);
 }
 if(memcmp(saved_table,table,sizeof(table)))return 0;
 value=0xdeadf00d;
 return !user8(out,&value,4,1)&&!memcmp(saved_pool,pool,sizeof(pool));
}
int main(void){
 unsigned a=ALLOC(32*4096,4),b=ALLOC(4096,4),o=ALLOC(8192,4),ro=ALLOC(4096,2);
 CHECK(a&&b==a+32*4096&&o&&ro,"fixture");
 CHECK(!map8(IMAGE,8192,5)&&!map8(DATA,12288,3)&&!map8(PE32_THUNKS1410,4096,5)&&!map8(PE32_STACK1410,4096,3),"fixture map");
 space.compat_data36[0].start=DATA;
 space.compat_data36[0].end=DATA+8192;
 space.compat_data36[1].start=DATA+8192;
 space.compat_data36[1].end=DATA+12288;
 unsigned initial=virtual_pages141;
 uint8_t pattern[4096];
 for(unsigned i=0;i<4096;i++)pattern[i]=(uint8_t)(i*137u+83u);
 for(unsigned i=0;i<32;i++)CHECK(!user8(a+i*4096,pattern,4096,1),"fill");
 CHECK(change(a+4096,4096,2,o,4),"RW to RO");
 CHECK(change(a+4095,2,0x20,o,4),"first page and rounding");
 CHECK(change(a+4096,1,4,o+4094,0x20),"RX to RW");
 CHECK(change(a+65535,8194,2,o,4),"interior block");
 CHECK(change(b-1,1,0x20,o,4),"last byte");
 CHECK(deny(a,0,2,o,87),"zero length");
 CHECK(deny(a,UINT32_MAX,2,o,87),"wrap");
 CHECK(deny(a,1,0x40,o,87),"RWX");
 CHECK(deny(a,1,1,o,87)&&deny(a,1,0x104,o,87),"unsupported");
 CHECK(deny(b-1,2,4,o,487),"reservation edge");
 CHECK(deny(b+4096,1,4,o,487),"reservation slack");
 CHECK(deny(a+4096,4080,2,0,998),"null output");
 CHECK(deny(a+4096,4080,2,ro,998),"read-only output");
 CHECK(deny(a+4096,4080,2,o+8190,998),"split output");
 CHECK(deny(a+4096,4080,2,UINT32_MAX-1,998),"wrapping output");
 uint64_t*middle=pte8(a+7*4096,0),saved=*middle;
 *middle=0;
 CHECK(deny(a+6*4096,3*4096,2,o,487),"missing middle");
 *middle=saved;
 CHECK(change(DATA+1,8191,2,o,4),"image readonly");
 CHECK(change(DATA+11,16,4,o,2),"image restore");
 CHECK(change(DATA+8192,1,2,o,4),"second data section");
 CHECK(deny(DATA,10,0x20,o,5),"image executable");
 CHECK(deny(DATA+8191,2,4,o,487),"cross-section");
 CHECK(deny(IMAGE,1,4,o,487),"image text");
 CHECK(deny(PE32_STACK1410,1,2,o,487),"stack");
 CHECK(deny(PE32_THUNKS1410,1,4,o,487),"thunks");
 unsigned seed=0xb62b061u,expected[32];
 for(unsigned i=0;i<32;i++)expected[i]=perm(a+4096*i);
 for(unsigned i=0;i<96;i++){
  seed=seed*1664525u+1013904223u;
  unsigned start=seed%(32*4096);
  seed=seed*1664525u+1013904223u;
  unsigned bytes=1+seed%(32*4096-start);
  unsigned mode=(unsigned[]){2,4,0x20}[i%3];
  CHECK(change(a+start,bytes,mode,o,expected[start/4096]),"mixed transitions");
  for(unsigned k=start/4096;k<=(start+bytes-1)/4096;k++)expected[k]=mode;
 }
 CHECK(virtual_pages141==initial&&space.resident_pages==initial&&space.commit_pages==initial,"accounting");
 CHECK(RELEASE(a)&&deny(a,4096,4,o,487),"released");
 CHECK(ALLOC(4096,4)==a&&perm(a)==4,"reused");
 puts("matched");return 0;
}
"""
mutations=[
 ("RW to RO","*entry=(*entry&~(NX|UINT64_C(2)))|bits;",""),
 ("first page and rounding","if(va==first)old=","old="),
 ("RX to RW","mode==4?2:0","mode==4?0:0"),
 ("last byte","while(slot&&!regions[slot])--slot;",""),
 ("zero length","!bytes||bytes-1>UINT32_MAX-address","!bytes?0:bytes-1>UINT32_MAX-address"),
 ("wrap","bytes-1>UINT32_MAX-address||",""),
 ("RWX","mode!=2&&mode!=4&&mode!=0x20","mode!=2&&mode!=4&&mode!=0x20&&mode!=0x40"),
 ("reservation edge","owned=end<=base+","owned=first<base+"),
 ("split output","!user_access142(output,sizeof(old),2)||",""),
 ("missing middle","if(!entry||(*entry&5)!=5)","if(va==first&&(!entry||(*entry&5)!=5))"),
 ("second data section","i<32&&space->compat_data36","i<1&&space->compat_data36"),
 ("image executable","if(mode==0x20)return pe32_error1410(5,0);",""),
 ("cross-section","end<=space->compat_data36[i].end","first<space->compat_data36[i].end"),
 ("RW to RO","|bits;\n  invalidate(va);","|bits;"),
]
with tempfile.TemporaryDirectory() as tmp:
    d=Path(tmp)
    for i,(wanted,old,new) in enumerate([("matched",None,None)]+mutations):
        if old and src.count(old)!=1:
            raise ValueError((old,src.count(old)))
        body=src.replace(old,new) if old else src
        (d/"host.c").write_text(body+tests,encoding="utf-8")
        exe=f"test{i}.exe"
        subprocess.run(["clang","-std=c11","-Werror","-O1","host.c","-I",str(Path("include").resolve()),"-o",exe],cwd=d,check=True)
        result=subprocess.run([str(d/exe)],cwd=d,text=True,capture_output=True,timeout=10)
        if result.returncode!=int(bool(i)) or result.stdout.strip()!=wanted:
            raise RuntimeError((i,wanted,result))
        print("detected" if i else "production",i,wanted,repr(old),flush=True)
print("96 mixed transitions plus targeted checks. Simulated page tables and physical memory. Synthetic writable image ranges. No guest or real TLB execution.")
