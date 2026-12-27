"""X36.1. On Windows x64, run python move.py from source root with clang.
Compile the batch-move branch, staging checks, kernel run allocator and V6.
RAM disk, low virtual pages as physical memory, controlled caller/path and I/O.
"""
from pathlib import Path
import tempfile, hashlib, subprocess

def read(name):
    p=Path(name)
    print(p.as_posix(),hashlib.sha256(p.read_bytes()).hexdigest())
    return p.read_text(encoding="utf-8")

def part(s,a,b):
    return s[s.index(a):s.index(b,s.index(a))]

pages=read("kernel/memory/pages.c")
read("include/engine/process.h")
transaction=read("kernel/windows8/transaction147.inc")
grants=read("kernel/windows8/path-access147.inc")
proc=read("kernel/windows8/process.c")
for f in ["storage/volume6.h","wintxn147.h","winproduct147.h","windows8.h"]:
    read("include/engine/"+f)
read("runtime/sha256.c")
read("kernel/storage/volume6.c")
src=r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <engine/windows8.h>
#include <engine/storage/volume6.h>
#include <engine/wintxn147.h>
#define CODE "{A23B657D-838B-4C9B-8F9D-386E50C1A76B}"
#define ROOT WIN_PRODUCT_BASE147 CODE
#define PAGE 4096
#define BLOCKS 2048
static unsigned char disk[BLOCKS*PAGE],io8[PAGE];
static v6_volume vol;
#define m6_volume() (&vol)
static unsigned fail_write,write_errors,authority,deny_path,fail_copy,locked,copies,moved,checked,bad_copy;
static unsigned io_read(void*c,uint64_t i,void*p,unsigned n){
 if(i>=BLOCKS||n!=PAGE)abort();
 memcpy(p,disk+PAGE*i,n);return 0;
}
static unsigned io_write(void*c,uint64_t i,void*p,unsigned n){
 if(i>=BLOCKS||n!=PAGE)abort();
 if(fail_write){fail_write=0;write_errors++;return 1;}
 memcpy(disk+PAGE*i,p,n);

 return 0;
}
static unsigned flush(void*c){return 0;}
static void attach(void){memset(&vol,0,sizeof vol);vol.blocks=BLOCKS;vol.read=io_read;vol.write=io_write;vol.flush=flush;}
static w8_mailbox input8={.user_root="/Users/Guest",.product_root=ROOT,.source="/Users/Guest/Update.msi",.process_id=66,.command=W8_INSTALL},*job8=&input8;
__declspec(dllimport) void* __stdcall VirtualAlloc(void*,size_t,unsigned,unsigned);
static uintptr_t arena;
static v6_move original[V6_GROUP],caller[V6_GROUP];
static unsigned count;
"""
src+=part(pages,'#define WORDS','static NORETURN void corrupt')
src+='static NORETURN void corrupt(void){abort();}\n'
src+=pages[pages.index('#ifdef ENGINE_M9\n/* Optional contiguous'):]
src+=part(proc,'static unsigned length8(','static void group_peak142')
src+=r"""
static unsigned path_append143(char*a,const char*b,unsigned n){
 if(strlen(a)+strlen(b)>=n)return 206;
 strcat(a,b);return 0;
}
#define append8 path_append143
static v6_entry*find8(const char*s){
 for(unsigned i=0;i<V6_ENTRIES;i++)if(vol.entries[i].kind&&equal8(s,vol.entries[i].path))return vol.entries+i;
 return NULL;
}
#define FILE_OBJECTS143 64
#define file_object_slot143(p) ((locked&&equal8(p,original[count-1].to))?0:64)
#define installer_authority147() authority
static void metadata_path143(const char*path,char*out){strcpy(out,"/NoAttachedMetadata");}
"""
src+=part(grants,'static unsigned bundle_control_path1410','static unsigned bundle_installer_path1412')
src+=part(transaction,'static unsigned installer_user_grant147','static int64_t staging_move147')
src+=r"""
static int path8(const char*s,unsigned write){
 return write&&prefix8(s,ROOT)&&!(deny_path&&equal8(s,original[count-1].to));
}
static int user8(uint64_t a,void*out,unsigned n,unsigned write){
 copies++;
 if(write||a!=(uintptr_t)caller||n!=count*sizeof(v6_move)||(uintptr_t)out!=arena||
    pages_stats().current_pages!=(n+4095)/4096){bad_copy++;return 1;}
 memcpy(out,caller,fail_copy?n/2:n);
 memset(caller,0,sizeof(caller));
 return fail_copy;
}
static int64_t observe_check(const char*a,const char*b){
 checked++;
 return staging_check147(a,b);
}
static unsigned observe_move(v6_volume*v,const v6_move*items,unsigned n){
 moved++;
 if((uintptr_t)items!=arena||n!=count||memcmp(items,original,n*sizeof(*items))||pages_stats().current_pages!=(n+7)/8){
  bad_copy++;return V6_INVALID;
 }
 return v6_move_files(v,items,n);
}
#define staging_check147 observe_check
#define v6_move_files observe_move
static int64_t batch(uint64_t a,uint64_t b,uint64_t c,uint64_t d,uint64_t e){
"""
src+=part(proc,' case W8_SYS_MOVE:{','#endif').split('#ifdef ENGINE_M14')[1]
src+=r"""
 abort();
}
#undef staging_check147
#undef v6_move_files
"""
tests=r"""
#define CHECK(x,msg) do{if(!(x)){puts(msg);return 1;}}while(0)
static void names(void){
 for(unsigned i=0;i<V6_GROUP;i++){
  snprintf(original[i].from,256,ROOT "/.EngacerMSI/f-%u.bin",i);
  snprintf(original[i].to,256,ROOT "/p-%u.bin",i);
 }
 memcpy(caller,original,sizeof(caller));
}
static int seed(void){
 names();attach();
 CHECK(!v6_format(&vol)&&!v6_mkdir(&vol,"/Applications")&&!v6_mkdir(&vol,"/Applications/Windows")&&
       !v6_mkdir(&vol,ROOT)&&!v6_mkdir(&vol,ROOT "/.EngacerMSI"),"directories");
 for(unsigned i=0;i<V6_GROUP;i++){
  unsigned done=0;
  CHECK(!v6_stream_begin(&vol,original[i].from,4)&&!v6_stream_append(&vol,&i,4)&&!v6_stream_seal11(&vol),"stage");
  while(!done)CHECK(!v6_stream_check11(&vol,&done),"stage read");
  CHECK(!v6_collect(&vol),"collect");
 }
 FILE*f=fopen("seed.img","wb");if(!f||fwrite(disk,1,sizeof(disk),f)!=sizeof(disk))abort();fclose(f);
 return 0;
}
static int run(unsigned c){
 names();memset(&stats,0,sizeof stats);pages_limit(0);
 FILE*f=fopen("seed.img","rb");if(!f||fread(disk,1,sizeof(disk),f)!=sizeof(disk))abort();fclose(f);
 attach();CHECK(!v6_mount(&vol),"mount");
 count=c==1?1:c==2?8:c==3?9:128;
 authority=c!=4;deny_path=c==5;fail_copy=c==6;locked=c==7;fail_write=c==8;
 bad_copy=checked=moved=copies=write_errors=0;
 if(c==9)pages_limit(15);
 if(c==10)caller[127].from[255]='X';
 if(c==11)caller[127].to[255]='X';
 if(c==12)strcpy(caller[127].from,ROOT "/.EngacerMSI/absent");
 if(c==13)count=0;
 if(c==14)count=129;
 if(c==15)input8.command=W8_RUN;
 else input8.command=W8_INSTALL;
 int64_t result=batch((uintptr_t)caller,count,3,c==16,c==17);
 const int want[]={0,0,0,0,-87,-5,-998,-32,-1117,-8,-5,-5,-2,-87,-87,-87,-87,-87};
 const char*labels[]={"full","single","exact page","rounded","authorization","late path","partial input","lock","write failure","allocation","source end","target end","missing source","zero count","excess count","wrong command","reserved d","reserved e"};
 unsigned early=c==4||c>=13;
 CHECK(!pages_stats().current_pages&&!memcmp(free_bits,managed,sizeof(free_bits)),"release");
 CHECK(result==want[c]&&!bad_copy,labels[c]);
 CHECK(pages_stats().peak_pages==(early||c==9?0:(count+7)/8),"page count");
 CHECK(pages_stats().allocation_failures==(c==9),"allocation count");
 CHECK(copies==(early||c==9?0:1),"snapshot count");
 CHECK(checked==(early||c==6||c==9?0:count-(c==5||c==10||c==11)),"staging checks");
 CHECK(moved==(c<=3||c==8)&&write_errors==(c==8),"publication count");
 attach();CHECK(!v6_mount(&vol),"remount");
 for(unsigned i=0;i<V6_GROUP;i++){
  unsigned moved_here=c<=3&&i<count,got=0,value=0;
  const char*live=moved_here?original[i].to:original[i].from;
  CHECK(!find8(moved_here?original[i].from:original[i].to)&&!v6_verify(&vol,live)&&
   !v6_read(&vol,live,0,&value,4,&got)&&got==4&&value==i,"persisted bytes");
 }
 return 0;
}
int main(int argc,char**argv){
 for(uintptr_t p=0x20000000;p<0x3f000000&&!arena;p+=0x1000000)
  arena=(uintptr_t)VirtualAlloc((void*)p,65536,0x3000,4);
 if(!arena||arena%65536)abort();
 for(unsigned i=0;i<16;i++){
  unsigned page=(unsigned)(arena>>12)+i;
  free_bits[page/64]|=UINT64_C(1)<<(page%64);
 }
 memcpy(managed,free_bits,sizeof(managed));
 int t=atoi(argv[1]);
 if(t<0){if(seed())return 1;for(int c=0;c<=17;c++)if(run(c))return 1;}
 else if(run(t))return 1;
 puts("matched");return 0;
}
"""
mutations=[
 (0,"release","while(pages)page_free","while(pages>1)page_free"),
 (6,"release","while(pages)page_free","while(!status&&pages)page_free"),
 (7,"lock","else status=staging_check147(from,to);","else status=0;"),
 (8,"write failure","(unsigned)b))status=-1117;","(unsigned)b))status=-87;"),
 (9,"allocation","if(!base)return -8;","if(!base)return 0;"),
 (5,"late path","||!path8(to,1)",""),
 (6,"partial input","? -998:0;".replace(" ",""),"?-87:0;"),
 (3,"rounded","b*sizeof(v6_move)+4095","b*sizeof(v6_move)"),
 (0,"full","v6_move_files(m6_volume(),moves,(unsigned)b)","v6_move_files(m6_volume(),(v6_move*)(uintptr_t)a,(unsigned)b)"),
 (10,"source end","from[255]||to[255]","to[255]"),
 (11,"target end","from[255]||to[255]","from[255]"),
 (16,"reserved d","b>V6_GROUP||d||e","b>V6_GROUP||e"),
]
with tempfile.TemporaryDirectory() as tmp:
    d=Path(tmp)
    base=["clang","-D_CRT_SECURE_NO_WARNINGS","-std=c11","-Werror","-DENGINE_M3","-DENGINE_M9","-DENGINE_M7","-DENGINE_M8","-DENGINE_M11","-DENGINE_M14","-I",str(Path("include").resolve())]
    for f in ["kernel/storage/volume6.c","runtime/sha256.c"]:
        subprocess.run(base+["-O2","-c",str(Path(f).resolve()),"-o",Path(f).stem+".obj"],cwd=d,check=True)
    for i,(case,wanted,old,new) in enumerate([(-1,"matched",None,None)]+mutations):
        if old and src.count(old)!=1:
            raise ValueError((old,src.count(old)))
        body=src.replace(old,new) if old else src
        (d/"host.c").write_text(body+tests,encoding="utf-8")
        exe=f"test{i}.exe"
        subprocess.run(base+["-O0","host.c","volume6.obj","sha256.obj","-o",exe],cwd=d,check=True)
        result=subprocess.run([str(d/exe),str(case)],cwd=d,text=True,capture_output=True,timeout=90)
        if result.returncode!=int(bool(i)) or result.stdout.strip()!=wanted:
            raise RuntimeError((i,wanted,result))
        print("detected" if i else "production",i,wanted,repr(old),flush=True)
print("18 cases. Real run allocator and V6 remount. Controlled low-memory pool, user copy and path grants, no guest execution.")
