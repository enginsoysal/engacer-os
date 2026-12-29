"""Run from X26 source root: python host.py path/to/fasmw17335.zip
Requires Python 3 and clang. Maps the original PE32 file as data only.
No execution of imported code, no guest or disk I/O in this test.
"""
import zipfile,sys
from pathlib import Path
import tempfile, hashlib, subprocess, struct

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

source+=r"""

#define SPACES142 2
#define W8_MAILBOX UINT64_C(0x100800000)
#define W8_ENVIRONMENT143 UINT64_C(0x100900000)
#define THREADS142 16
#define THREAD_APCS1411 16
typedef struct {uint64_t environment;unsigned environment_bytes;} w8_process_request;
"""
source+=portion(proc,'#define THREAD_STACK142','} thread142;')+'} thread142;\n'
source+=r"""

#define W8_FILE_TAG143 UINT64_C(0x10000000)
typedef struct {unsigned shared,generation,live,legacy,object;uint64_t position;} file8;
typedef struct {uint64_t size;} file_object143;
static file_object143 object={123456},*file_objects143[]={&object};
typedef struct {unsigned compat_error[16],compat_image36,compat_size36,compat_headers36,seal_mask36,file_oem36;struct {uint32_t start,end;} compat_data36[32];uint16_t *compat_regions22;file8 files[32];unsigned compat_x86;thread142 threads[16];uint64_t thread_duplicates1411[16],thread_duplicate_targets1411[16];} private_space142;
#define files8 (space.files)

static private_space142 space,parent,*spaces142[]={&space,&parent};
static unsigned current142,active_space142; static unsigned thread_token142(unsigned i){return 0x40000100+i;} 
static struct {unsigned process_id; char product_root[256],source[256],startup_command[1200];uint64_t environment;unsigned environment_bytes;} mail[2]={{63,"/Applications/Windows/sample","/Applications/Windows/sample/bin/FASM.EXE","FASM.EXE -m 8192 source.txt output.dat",0,0}};
#define input8 (mail[active_space142])
#define threads142 (spaces142[active_space142]->threads)
static unsigned virtual_pages141,failmap;
static void serial_text(const char *text){(void)text;}
static void serial_hex(uint64_t u){(void)u;}
static uint64_t entries[2][131072];
static _Alignas(4096) uint8_t memory[512][4096];
static unsigned used[512];
static uint64_t *pte8(uint64_t a,unsigned create){
 (void)create;
 if(a<0x40000000||a>=0x60000000)return NULL;
 return &entries[active_space142][(a-0x40000000)>>12];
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

source+=portion(proc,'static unsigned length8(', 'static int prefix8(')+portion(proc,'static int prefix8(', '\n')+'\n'
source+=portion(proc,'static unsigned string8(', '\n')+'\n'
source+=r"""
static uint64_t allocate8(void){
 for(unsigned i=0;i<512;i++)if(!used[i]){used[i]=1;memset(memory[i],0,4096);return (uintptr_t)memory[i];}
 return 0;
}
static unsigned w8_user_range1410(unsigned x,uint64_t a,uint64_t n){return x&&user_range8(a,n);}
static uint8_t io8[4096];
typedef struct {unsigned kind,size;char path[256];uint8_t data[200000];} v6_entry;
#define V6_ENTRIES 2
typedef struct {v6_entry entries[V6_ENTRIES];} v6_volume;
static v6_volume volume;
#define image_file volume.entries[0]
static unsigned damaged;
static v6_entry *find8(const char *p){return !strcmp(p,image_file.path)?&image_file:NULL;}
static int exact8(const char *p,unsigned off,void *buf,unsigned n){
 v6_entry *f=find8(p);
 if(!f||off>f->size||n>f->size-off)return 1;
 memcpy(buf,f->data+off,n);return 0;
}
static v6_volume *m6_volume(void){return &volume;}
static int v6_verify(v6_volume *v,const char *path){return v!=&volume||(damaged&&find8(path)==&image_file);}
static int path8(const char *path,unsigned write){return !write&&prefix8(path,input8.product_root);}
static int init(v6_entry *f,const char *name){
 FILE *fp=fopen(name,"rb");
 if(!fp)return 1;
 snprintf(f->path,256,"/Applications/Windows/sample/bin/%s",name);f->kind=1;f->size=(unsigned)fread(f->data,1,sizeof(f->data),fp);
 fclose(fp);return !f->size;
}
"""
mapper=read('kernel/windows8/pe32_1410.inc')
header=read('include/engine/winpe32_1410.h')
source+=header.replace('#include <engine/base.h>','#include <stddef.h>')
source+=mapper.replace('#include <engine/winpe32_1410.h>','')
source+=portion(calls,'static unsigned pe32_error1410(', '#include "pe32_memory22.inc"')
source+='static int pe32_trace20(void){return 0;} static void pe32_field20(unsigned n){(void)n;}\n'
codec=read('kernel/windows8/unicode143.inc')
source+=codec.replace('#include "unicode-table143.inc"',read('kernel/windows8/unicode-table143.inc'))
source+=api[api.index('typedef struct {const char *name;'):].replace('#include "pe32_seh36.inc"',read('kernel/windows8/pe32_seh36.inc')).replace('#include "pe32_cpp36.inc"',read('kernel/windows8/pe32_cpp36.inc'))
files=read("kernel/windows8/files143.inc")
source+=portion(files,"static uint64_t file_token143(","#ifdef ENGINE_M14")
source+="static uint64_t file_capacity36(void){return 1ULL<<30;}\n"
source+=portion(files,"static int64_t file_seek143(","static unsigned file_try_lock143(")
source+=r"""

typedef struct {unsigned total_pages,current_pages;} page_stats;
static page_stats stats={16384,4096};
static page_stats pages_stats(void){return stats;}
static unsigned clock_failed;
typedef struct {char native[1024];} w8_path_result143;
static int64_t path_text26(const char *text,uint64_t directory,w8_path_result143 *result,uint64_t flags){
 if(directory||flags)return -87;
 copy8(result->native,text,1024);return 0;
}
static int64_t path_user_resolve1410(uint64_t a,uint64_t b,w8_path_result143 *r,uint64_t f){
 (void)a;(void)b;(void)r;(void)f;return -50;
}
static int64_t file_open143(const char *path,unsigned access,unsigned share,unsigned creation,unsigned flags,unsigned legacy){
 if(strcmp(path,"payload.dat")||access!=18||share!=1||creation!=2||flags||legacy)return -87;
 return 4;
}
"""
source+=read("include/engine/network/clock.h")
source+=read("kernel/network/calendar.c").replace("#include <engine/network/clock.h>","")
source+='unsigned clock7_read(clock7_time *out){return clock_failed||clock7_calendar(2024,2,29,12,34,56,out);}\n'
source+=read("include/engine/winfilecp36.h")
source+=portion(read("kernel/windows8/path143.inc"),"static int64_t path_ansi_mode36(","#endif")
source+=portion(calls,"static uint32_t pe32_create_file1410(","static uint32_t pe32_read1410(")
source+=portion(proc,"#define PE32_BLOCKS22","#define PE32_END36")
# GetTempPathW has its own X32 path-policy tests. This harness only
# supplies the path model used by the X26 console calls.
console=read("kernel/windows8/pe32_console26.inc")
source+=console[:console.index("static uint32_t pe32_temp32(")]+console[console.index("static uint32_t environment26("):]
source+=r"""
"""
process=read('kernel/windows8/process142.inc')
source+=portion(proc,'static void reap_threads142(void){','#ifdef ENGINE_M14')
source+='#define ENGINE_M14\n'
source+=portion(process,'static unsigned environment_copy143(', 'static unsigned registry_fold143(')+'#endif\n'
tests=r"""
#define CHECK(x,msg) do { if(!(x)){puts(msg);return 1;} } while(0)
static uint32_t word(uint32_t address){
 uint32_t value;
 if(user8(address,&value,4,0))__builtin_trap();
 return value;
}
int main(void){
 CHECK(!init(&image_file,"FASM.EXE"),"input");
 uint64_t ip=0,sp=0;
 damaged=1;
 CHECK(pe32_start1410(input8.source,&ip,&sp,0)&&!virtual_pages141,"verification");
 damaged=0;
 CHECK(!pe32_start1410(input8.source,&ip,&sp,0),"map");
 CHECK(space.compat_data36[0].start==0x4101c000&&space.compat_data36[0].end==0x41024000&&
       space.compat_data36[1].start==0x41024000&&space.compat_data36[1].end==0x41025000&&
       !space.compat_data36[2].start,"data extents");
 CHECK(ip==0x41001000&&sp==0x5feffffc&&word(sp)==0x40000ff0,"entry");
 CHECK(!user_access142(ip,1,2)&&user_access142(ip,1,4)&&!user_access142(sp,1,4),"permissions");
 const char *names[]={"ExitProcess","CreateFileA","ReadFile","WriteFile","CloseHandle","SetFilePointer","GetCommandLineA","GetEnvironmentVariableA","GetStdHandle","VirtualAlloc","VirtualFree","GetTickCount","GetSystemTime","GlobalMemoryStatus"};
 const unsigned pops[]={4,28,20,20,4,16,0,12,4,16,12,0,4,4};
 for(unsigned i=0;i<14;i++){
  uint32_t addr=word(0x41024028+i*4),slot=(addr-0x40000000)/16;
  CHECK(addr%16==0&&slot<sizeof(pe32_kernel1410)/sizeof(pe32_kernel1410[0])&&!strcmp(names[i],pe32_kernel1410[slot].name),"IAT");
  CHECK(user_access142(addr,10,4)&&!user_access142(addr,10,2)&&word(addr+1)==0x14100000+slot,"gate");
  CHECK((word(addr+5)&0xffffff)==0xc280cd&&(word(addr+8)&65535)==pops[i],"stdcall");
 }
"""
tests+=r"""
 CHECK(!pe32_find_api1410("KERNEL32.dll","free")&&!pe32_find_api1410("MSVCRT.dll","ExitProcess")&&
       !pe32_find_api1410("other.dll","malloc")&&!pe32_find_api1410("msvcrt.dll","Free"),"CRT namespace");
 for(unsigned i=0;i<2;++i){
  uint32_t gate=pe32_find_api1410("MSVCRT.dll",i?"free":"malloc");
  uint32_t index=i?X86_CFREE36:X86_MALLOC36;
  CHECK(gate==PE32_THUNKS1410+16*index&&word(gate+1)==PE32_GATE_FIRST1410+index&&
        pe32_kernel1410[index].arguments==1,"CRT binding");
  CHECK(user_access142(gate,8,4)&&!user_access142(gate,8,2)&&(word(gate+5)&0xffffff)==0xc380cd,"cdecl");
 }
 CHECK(word(0x41001002)==0x4101c6c7&&word(0x41001035)==0x4101c1ac,"relocation");
"""
tests+=r"""
 #define CALL(api,...) pe32_console26(api,(uint32_t[8]){__VA_ARGS__})
 #define ERR space.compat_error[current142]
 const unsigned out=0x5fef0600u;
 files8[4]=(file8){.live=1,.generation=11};
 const unsigned handle=0x10000164u;
 CHECK(CALL(X86_SEEK26,handle,123,0,0)==123&&files8[4].position==123,"seek begin");
 CHECK(CALL(X86_SEEK26,handle,5,0,1)==128&&files8[4].position==128,"seek current");
 CHECK(CALL(X86_SEEK26,handle,-9,0,2)==123447&&files8[4].position==123447,"seek end");
 CHECK(CALL(X86_SEEK26,handle,-1,0,0)==UINT32_MAX&&files8[4].position==123447,"negative seek");
 CHECK(CALL(X86_SEEK26,handle-32,0,0,0)==UINT32_MAX&&ERR==6&&files8[4].position==123447,"stale seek");
 const unsigned command=CALL(X86_COMMAND_A26,0);
 char result[256]={0};
 CHECK(command&&!user8(command,result,strlen(input8.startup_command)+1,0)&&!strcmp(result,input8.startup_command),"command");
 CALL(X86_TIME26,out);
 uint16_t stamp[8],expected[]={2024,2,4,29,12,34,56,0};
 CHECK(!user8(out,stamp,sizeof(stamp),0)&&!memcmp(stamp,expected,sizeof(stamp)),"leap day");

 clock_failed=1;CALL(X86_TIME26,out);
 CHECK(ERR==31,"clock failure");
 CALL(X86_MEMORY26,out);
 CHECK(word(out)==32&&word(out+4)==25&&word(out+8)==67108864&&word(out+12)==50331648,"capacity");
 uint16_t regions[2048]={1,17};
 space.compat_regions22=regions;
 CALL(X86_MEMORY26,out);
 CHECK(word(out+24)==134217728&&word(out+28)==134217728-196608,"virtual memory");
 uint32_t cb=64;
 CHECK(!CALL(X86_MEMORY_EX36,out)&&ERR==87&&word(out)==32,"memory length");
 CHECK(!user8(out,&cb,4,1)&&CALL(X86_MEMORY_EX36,out)==1&&word(out+48)==134217728-196608,"memory free");
 stats.total_pages=2097152;
 CHECK(CALL(X86_MEMORY_EX36,out)&&word(out+12)==2&&word(out+20)==1,"memory high");
 stats.total_pages=16384;
 const uint16_t env[]={'X','=','1',0,'P','a','T','h','=','A','B','C',0,0};
 input8.environment=out+256;input8.environment_bytes=sizeof(env);
 CHECK(!user8(input8.environment,(void*)env,sizeof(env),1)&&!user8(out,"PATH",5,1),"setup");
 CHECK(CALL(X86_ENV26,out,0,0)==4,"env size");
 CHECK(CALL(X86_ENV26,out,out+128,4)==3&&word(out+128)==0x00434241&&!ERR,"env match");
 CHECK(!CALL(X86_ENV26,out+1,out+128,4)&&ERR==203,"env missing");
 CHECK(!CALL(X86_ENV26,out,0x5fefffff,4)&&ERR==998,"env range");
 const char utf8name[]="\xc4\xb0\xe6\xbc\xa2\xf0\x9f\x8c\x8d";
 w8_path_result143 pathcheck;
 for(unsigned mode=0;mode<2;mode++){
  spaces142[active_space142]->file_oem36=mode;
  CHECK(!user8(out,(void*)utf8name,sizeof(utf8name),1)&&!path_ansi26(out,&pathcheck)&&
        !strcmp(pathcheck.native,utf8name),"Unicode path");
 }
 spaces142[active_space142]->file_oem36=0;
 CHECK(!user8(out,"payload.dat",12,1),"path seed");
 uint32_t request[7]={out,0x40000000u,1,0,2,0,0};
 CHECK(pe32_create_file1410(request,1)==handle,"ANSI open");
 CHECK(!user8(out,"\x80",2,1)&&pe32_create_file1410(request,1)==UINT32_MAX&&ERR==1113,"ANSI refusal");
 CHECK(CALL(X86_SEEK26,handle,123,0x5fefffff,0)==UINT32_MAX&&ERR==998&&files8[4].position==123447,"seek range");

 const uint16_t inherited[]={'K','e','y','=','F','i','r','s','t',0,0};
 w8_process_request req={0x44000000,sizeof(inherited)};
 space.compat_x86=1;
 active_space142=1;
 CHECK(!map8(req.environment,4096,3)&&!user8(req.environment,(void*)inherited,sizeof(inherited),1),"parent");
 CHECK(!environment_copy143(&req,1,0)&&active_space142==1&&!input8.environment,"copy environment");
 CHECK(!user8(req.environment,"X",1,1),"change parent");
 active_space142=0;
 uint32_t worker=0x58020000;
 CHECK(!map8(worker,65536+8192,3)&&!user8(worker,"KEY",4,1),"worker");
 threads142[0]=(thread142){.state=T142_READY,.teb=0x5fe00000,.low=0x5fef0000,.top=0x5ff00000};
 threads142[1]=(thread142){.state=T142_READY,.teb=worker+65536,.low=worker,.top=worker+65536};
 current142=1;
 CHECK(CALL(X86_ENV26,worker,worker+128,6)==5&&!user8(worker+128,result,6,0)&&!memcmp(result,"First",6),"before exit");
 CHECK(!user8(worker+128,"stale",6,1),"clear destination");
 threads142[0].state=T142_EXITED;
 reap_threads142();
 CHECK(!*pte8(0x5fe00000,0)&&!*pte8(0x5fef0000,0)&&threads142[1].state==T142_READY,"main teardown");
 CHECK(CALL(X86_ENV26,worker,worker+128,6)==5&&!user8(worker+128,result,6,0)&&!memcmp(result,"First",6),"environment lifetime");
 puts("matched");return 0;
}
"""
mutants=[
 ("CRT namespace",'library,"msvcrt.dll")?2:', 'library,"other.dll")?2:'),
 ("cdecl","stub[7]=0xc3","stub[7]=0xc2"),
 ("data extents","space36->compat_data36[used36].start=start;","space36->compat_data36[used36].start=start+4096;"),
 ("environment lifetime","destination=UINT32_C(0x5fb00000);","destination=PE32_TEB1410+4096u;"),
 ("seek end","int64_t distance=(int32_t)a[1]","int64_t distance=(uint32_t)a[1]"),
 ("seek range","user8(a[2],&high,4,0))return pe32_error1410(998","user8(a[2],&high,4,0))return pe32_error1410(87"),
 ("command","return COMMAND_A26;","return COMMAND_A26+1;"),
 ("leap day","(utc.days+6u)%7u","(utc.days+5u)%7u"),
 ("clock failure","pe32_error1410(31,0)","pe32_error1410(87,0)"),
 ("memory length","length!=64)","length==64)"),
 ("memory free","free_bytes,arena,remaining,0","free_bytes,arena,arena,0"),
 ("memory high","total,free_bytes,total,free_bytes","clamp26(total),free_bytes,total,free_bytes"),
 ("capacity","used*100/total","used*90/total"),
 ("virtual memory","regions[i]+15u","regions[i]+14u"),
 ("env size","if(a[2]<size)return size;","if(a[2]<size)return size-1;"),
 ("env size","if(c>='a'&&c<='z')c-=32;",""),
 ("env missing","return 203;","return 87;"),
 ("ANSI open","ansi?path_ansi26","!ansi?path_ansi26"),
 ("ANSI refusal","if(!decode_utf8_143(text,bytes,&at,&scalar))return -1113;","if(!decode_utf8_143(text,bytes,&at,&scalar))return -87;"),
 ("verification","!v6_verify(m6_volume(),source)&&\n        win_pe32_parse1410(","win_pe32_parse1410("),
 ("entry","*entry=base+image.entry","*entry=base+image.entry+1"),
 ("permissions","section->flags&0x20000000u?0:","section->flags&0x20000000u?NX:"),
 ("IAT","if(user8(base+iat,&target,sizeof(target),1))","if(user8(base+iat,&target,sizeof(target),0))"),
 ("gate","uint32_t call=PE32_GATE_FIRST1410+i","uint32_t call=PE32_GATE_FIRST1410+i+1"),
 ("stdcall","pe32_kernel1410[i].arguments*4","pe32_kernel1410[i].arguments*2"),
 ("relocation","value+=delta;","value+=delta+1;"),
]
with tempfile.TemporaryDirectory() as tmp:
    import sys
    sys.path.insert(0,str(Path("tools/build").resolve()))
    import m14_controls
    m14_controls.prepare(tmp,m14_controls.pinned_tools())
    d=Path(tmp)
    with zipfile.ZipFile(sys.argv[1]) as archive:
        data=archive.read("FASM.EXE")
    digest=hashlib.sha256(data).hexdigest()
    if digest!='7a67c0d0beebe8cc399166faf2269b94e58eb2b99574afee0dc82e845b5eb509':
        raise ValueError('Wrong fixture')
    print("FASM.EXE",digest)
    (d/'FASM.EXE').write_bytes(data)
    for i,(wanted,old,new) in enumerate([("matched",None,None)]+mutants):
        (d/"host.c").write_text((replace(source,old,new) if old else source)+tests)
        exe=f"trial{i}.exe"
        subprocess.run(["clang","-D_CRT_SECURE_NO_WARNINGS","-Wall","-Wextra","-Werror","-Wno-unused-function","-O2","host.c","-o",exe],cwd=d,check=True)
        result=subprocess.run([str(d/exe)],cwd=d,text=True,capture_output=True,timeout=10)
        if result.returncode!=int(bool(i)) or result.stdout.strip()!=wanted:
            raise RuntimeError((i,wanted,result))
        print("detected" if i else "production",i,wanted,repr(old))
print("Verified environment_copy143 and worker lookup before and after reap_threads142. Verified PE mapping, two relocations, 14 IAT addresses and stdcall argument widths.")
print("Validated ASCII open, command, environment, seeks, leap day, memory status. Time input, path resolution, file open, page tables and V6 simulated. PE32 file parsed as data only, no guest execution.")






