"""Run from X25 repository root with clang, lld-link and Python 3.
Builds fresh PE32 DLLs and checks production mapping and callback sequencing.
Host simulates page tables, private files and stdcall responses from DllMain.
Guest CPU execution and disk ownership checks are outside this harness.
"""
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

def fixtures(d):
    result=''
    for stem,body in [
        ('birch','__declspec(dllexport) int AddLeaf(int x){return count+x;}'),
        ('maple','__declspec(dllimport) int AddLeaf(int); __declspec(dllexport) int Blend(int x){return count+AddLeaf(x);}')]:
        (d/(stem+'.c')).write_text('volatile int count=17; int __stdcall DllMain(void *m,unsigned n,void *v){count+=n;return 1;} '+body)
        subprocess.run(['clang','-target','i686-pc-windows-msvc','-O1','-c',stem+'.c'],cwd=d,check=True)
        subprocess.run(['lld-link','/dll','/machine:x86','/entry:DllMain@12','/nodefaultlib','/timestamp:0','/out:'+stem+'.dll',stem+'.o']+(['birch.lib'] if stem=='maple' else []),cwd=d,check=True)
        data=(d/(stem+'.dll')).read_bytes()
        print(stem+'.dll',hashlib.sha256(data).hexdigest())
        def u32(i):return struct.unpack_from('<I',data,i)[0]
        def u16(i):return struct.unpack_from('<H',data,i)[0]
        pe=u32(60)
        opt=pe+24
        def fileoff(rva):
            for i in range(u16(pe+6)):
                s=opt+u16(pe+20)+40*i
                if u32(s+12)<=rva<u32(s+12)+u32(s+16):
                    return u32(s+20)+rva-u32(s+12)
            raise ValueError(rva)
        exports=fileoff(u32(opt+96))
        if u32(exports+20)!=1: raise ValueError('expected one export')
        symbol=u32(fileoff(u32(exports+28)))
        reloc=fileoff(u32(opt+136))
        offset=u32(reloc)+(u16(reloc+8)&4095)
        for key,value in dict(entry=u32(opt+16),symbol=symbol,fix=offset,
                              target=u32(fileoff(offset))-u32(opt+28),iat=u32(opt+192)).items():
            result+=f'#define {stem}_{key} {value}u\n'
    return result

proc=read('kernel/windows8/process.c')
api=read('kernel/windows8/pe32_apis1410.inc')
api=api.replace('#include "pe32_seh36.inc"',read('kernel/windows8/pe32_seh36.inc')).replace('#include "pe32_cpp36.inc"',read('kernel/windows8/pe32_cpp36.inc'))
calls=read('kernel/windows8/pe32_calls1410.inc')
dll=read('kernel/windows8/pe32_dll25.inc')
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
typedef struct {unsigned compat_image36,compat_size36,compat_x86,compat_error[16],seal_mask36,search_flags36;char *search_dir36;void *dll25;char *cwd36;} private_space142;
static private_space142 space={.compat_x86=1},*spaces142[]={&space};
static unsigned current142,active_space142; static unsigned thread_token142(unsigned i){return 0x40000100+i;} static void finish8(unsigned);
static struct {unsigned process_id; char product_root[256],source[256],user_root[256],windows_root[256],startup_directory[256];} input8={63,"/Applications/Windows/sample","/Applications/Windows/sample/bin/tool.exe","/Users/Guest","C:\\Program Files\\Sample",""};
static unsigned virtual_pages141,failmap;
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

source+=portion(proc,'static unsigned length8(', 'static int prefix8(')+portion(proc,'static int prefix8(', '\n')+'\n'
source+=portion(proc,'static unsigned string8(', '\n')+'\n'
source+=r"""
static uint64_t allocate8(void){
 for(unsigned i=0;i<512;i++)if(!used[i]){used[i]=1;memset(memory[i],0,4096);return (uintptr_t)memory[i];}
 return 0;
}
static unsigned w8_user_range1410(unsigned x,uint64_t a,uint64_t n){return x&&user_range8(a,n);}

static uint8_t io8[4096];
typedef struct {unsigned kind,size;char path[256];uint8_t data[65536];} v6_entry;
#define V6_ENTRIES 3
typedef struct {v6_entry entries[V6_ENTRIES];} v6_volume;
static v6_volume volume={.entries={[2]={2,0,"/Applications/Windows/sample/bin"}}};
#define maple volume.entries[0]
#define birch volume.entries[1]
static unsigned missing,damaged,outside;
static v6_entry *find8(const char *p){
 if(!strcmp(p,"/Applications/Windows/sample/bin/maple.dll"))return &maple;
 if(!strcmp(p,"/Applications/Windows/sample/bin/birch.dll"))return missing?NULL:&birch;
 outside++;return NULL;
}
static int exact8(const char *p,unsigned off,void *buf,unsigned n){
 v6_entry *f=find8(p);
 if(!f||off>f->size||n>f->size-off)return 1;
 memcpy(buf,f->data+off,n);return 0;
}
static v6_volume *m6_volume(void){return &volume;}
static int v6_verify(v6_volume *v,const char *path){return v!=&volume||(damaged&&find8(path)==&birch);}
static int path8(const char *path,unsigned write){return !write&&prefix8(path,input8.product_root);}
static int init(v6_entry *f,const char *name){
 FILE *fp=fopen(name,"rb");
 if(!fp)return 1;
 snprintf(f->path,256,"/Applications/Windows/sample/bin/%s",name);f->kind=1;f->size=(unsigned)fread(f->data,1,sizeof(f->data),fp);
 fclose(fp);return !f->size;
}
#define ENGINE_M14
#define W8_MSIEXEC1412 "/Tools/msiexec.exe"
typedef struct {char native[256];uint16_t windows[512];} w8_path_result143;
static int app_temp_enabled1410(void){return 0;}
static void app_work_root1411(const char *s,char *d){__builtin_trap();}
static unsigned app_data_enabled261207(void){__builtin_trap();}
static unsigned setup_scope_active1412(void){__builtin_trap();}
static void setup_stage_root1412(char *p){__builtin_trap();}
static unsigned protected_prepare143(const char *p){__builtin_trap();}
static unsigned app_work_grant1411(const char *p){__builtin_trap();}
"""
source+=read('kernel/windows8/unicode143.inc').replace('#include "unicode-table143.inc"',read('kernel/windows8/unicode-table143.inc'))
source+=read('kernel/windows8/path-core143.inc').replace('#include "unicode143.inc"','')
source+=portion(read('kernel/windows8/path143.inc'),'static unsigned path_user_string143','static int64_t path_user_resolve1410')
source+=portion(read('include/engine/windows8.h'),'#define W8_FIXED_PE_BASE1412','static inline unsigned w8_user_range1410(')
mapper=read('kernel/windows8/pe32_1410.inc')
header=read('include/engine/winpe32_1410.h')
source+=header.replace('#include <engine/base.h>','#include <stddef.h>')
source+=mapper.replace('#include <engine/winpe32_1410.h>','')
source+=portion(calls,'static unsigned pe32_error1410(', '#include "pe32_memory22.inc"')
source+='static int pe32_trace20(void){return 0;} static void pe32_field20(unsigned n){(void)n;}\n'
source+=portion(api,'typedef struct {const char *name;', 'static unsigned pe32_bind_imports1410(')
source+=portion(api,'static unsigned pe32_install_thunks1410(','static __attribute__((noinline)) unsigned pe32_command36(')
ex=read('kernel/windows8/pe32_exception1410.inc')
source+=portion(ex,'static unsigned pe32_executable1410(', 'static unsigned pe32_set_filter1410(')
source+=dll.replace('__asm__ volatile("invlpg (%0)"::"r"(va):"memory");','')
source+='static void finish8(unsigned code){(void)code;__builtin_trap();} static uint32_t gate(trap_frame *frame){\n'
source+=portion(calls,' if((uint32_t)frame->rax==X86_RESUME25', ' uint32_t api=(uint32_t)frame->rax-')
source+=' __builtin_trap();}\n'
tests=r"""
#define CHECK(x,msg) do { if(!(x)){puts(msg);return 1;} } while(0)
#define TEXT 0x5fe00000u
#define STACK 0x5fefff00u
#define CODE 0x40000007u
#define ERR space.compat_error[current142]
static uint32_t word(uint32_t address){
 uint32_t result;
 if(user8(address,&result,4,0))__builtin_trap();
 return result;
}
static void wide(const char *s){
 uint16_t name[128]={0};
 for(unsigned i=0;s[i];i++)name[i]=s[i];
 if(user8(TEXT,name,sizeof(name),1))__builtin_trap();
}
static trap_frame f;
static uint32_t start(unsigned api,uint32_t a,uint32_t b){
 f=(trap_frame){.cs=0x3b,.ss=0x23,.rflags=0x202,.rsp=STACK,.rip=CODE+api*16,.rbx=0xfedcba98};
 uint32_t args[2]={a,b};
 return pe32_dll25(&f,api,args);
}
static uint32_t symbol(uint32_t base,char *name){
 if(user8(TEXT+512,name,(unsigned)strlen(name)+1,1))__builtin_trap();
 return start(X86_PROC25,base,TEXT+512);
}
static uint32_t resume(uint32_t success){
 f.rip=PE32_DLL_RETURN25+10;f.rsp+=8;
 f.rbx=0x1234;
 f.rax=X86_RESUME25; if(user8(f.rsp+4,&success,4,1))__builtin_trap();
 return gate(&f);
}
static int callback(uint32_t base,uint32_t entry,unsigned reason){
 return f.rip==base+entry&&!( (f.rsp+4)&15 )&&word(f.rsp)==PE32_DLL_RETURN25&&
        word(f.rsp+4)==base&&word(f.rsp+8)==reason&&!word(f.rsp+12);
}
static int caller(unsigned api){
 return f.rip==CODE+api*16&&f.rsp==STACK&&f.rbx==0xfedcba98;
}
int main(void){
 CHECK(!init(&maple,"maple.dll")&&!init(&birch,"birch.dll"),"fixtures");
 CHECK(!map8(TEXT,4096,3)&&!map8(0x5fef0000,65536,3)&&!pe32_install_thunks1410(),"maps");
 const unsigned baseline=virtual_pages141;
 wide("../maple.dll");
 CHECK(!start(X86_LOAD25,TEXT,0)&&caller(X86_LOAD25)&&!outside,"basename");
 wide("maple.dll");missing=1;birch.kind=0;
 CHECK(!start(X86_LOAD25,TEXT,0)&&caller(X86_LOAD25)&&virtual_pages141==baseline,"missing dependency");
 missing=0;birch.kind=1;damaged=1;
 CHECK(!start(X86_LOAD25,TEXT,0)&&ERR==1117&&caller(X86_LOAD25)&&virtual_pages141==baseline,"verify");
 damaged=0;
 win_pe32_image1410 probe;
 CHECK(!pe32_parse_file1410(maple.path,&probe),"DLL as executable");
 unsigned offset=0;
 while(offset+8<maple.size&&memcmp(maple.data+offset,"AddLeaf",8))++offset;
 CHECK(offset+8<maple.size,"import fixture");
 maple.data[offset]='X';
 CHECK(!start(X86_LOAD25,TEXT,0)&&ERR==127&&caller(X86_LOAD25)&&virtual_pages141==baseline,"missing export");
 maple.data[offset]='A';
 for(unsigned i=1;i<=2;i++){
  failmap=i;
  CHECK(!start(X86_LOAD25,TEXT,0)&&caller(X86_LOAD25)&&virtual_pages141==baseline,"mapping failure");
 }
 start(X86_LOAD25,TEXT,0);
 uint32_t leaf=word(f.rsp+4);
 CHECK(leaf&&callback(leaf,birch_entry,1),"leaf attach");
 trap_frame saved=f;
 current142=1;
 CHECK(!start(X86_LOAD25,TEXT,0)&&ERR==170,"serialized");
 current142=0;f=saved;
 CHECK(word(leaf+birch_fix)==leaf+birch_target,"leaf relocation");
 CHECK(pe32_executable1410(leaf+birch_symbol)&&!pe32_executable1410(leaf+birch_target)&&!user_access142(leaf+birch_symbol,1,2),"protection");
 resume(1);
 uint32_t root=word(f.rsp+4);
 CHECK(root&&root!=leaf&&callback(root,maple_entry,1),"root attach");
 CHECK(word(root+maple_fix)==root+maple_target,"root relocation");
 CHECK(word(root+maple_iat)==leaf+birch_symbol,"IAT");
 CHECK(resume(1)==root&&caller(X86_LOAD25),"return");
 CHECK(symbol(root,"Blend")==root+maple_symbol,"export");
 CHECK(!symbol(root,"blend")&&!symbol(root,"Missing"),"unknown export");
 outside=0;
 CHECK(pe32_find_api1410("KERNEL32.dll","LoadLibraryA")==PE32_THUNKS1410+16*X86_LOAD_A36,"ANSI binding");
 CHECK(!start(X86_LOAD_A36,0,0)&&ERR==998,"ANSI address");
 CHECK(!user8(TEXT+512,"\xff.dll",6,1)&&!start(X86_LOAD_A36,TEXT+512,0)&&ERR==1113&&!outside,"ANSI encoding");
 CHECK(!user8(TEXT+512,"../maple.dll",13,1)&&!start(X86_LOAD_A36,TEXT+512,0)&&!outside,"ANSI basename");
 CHECK(!user8(TEXT+512,"maple.dll",10,1)&&start(X86_LOAD_A36,TEXT+512,0)==root&&caller(X86_LOAD_A36),"ANSI reference");
 CHECK(start(X86_FREE25,root,0)==1&&caller(X86_FREE25)&&symbol(root,"Blend")==root+maple_symbol,"ANSI release");
 CHECK(start(X86_LOAD25,TEXT,0)==root&&caller(X86_LOAD25),"second load");
 CHECK(start(X86_FREE25,root,0)==1&&caller(X86_FREE25)&&symbol(root,"Blend")==root+maple_symbol,"reference");
 start(X86_FREE25,root,0);
 CHECK(callback(root,maple_entry,0),"root detach");
 resume(1);
 CHECK(callback(leaf,birch_entry,0),"leaf detach");
 CHECK(resume(1)==1&&caller(X86_FREE25),"free");
 CHECK(virtual_pages141==baseline&&!*pte8(root,0)&&!*pte8(leaf,0),"cleanup");
 CHECK(!symbol(root,"Blend")&&!start(X86_FREE25,root,0),"unloaded");
 start(X86_LOAD25,TEXT,0);
 CHECK(callback(leaf,birch_entry,1),"retry");
 resume(0);CHECK(callback(leaf,birch_entry,0),"failed leaf detach"); CHECK(!resume(1)&&ERR==1114&&caller(X86_LOAD25)&&virtual_pages141==baseline,"failed leaf");
 start(X86_LOAD25,TEXT,0);
 resume(1);
 CHECK(callback(root,maple_entry,1),"retry root");
 resume(0);
 CHECK(callback(root,maple_entry,0),"failed root detach");resume(1);CHECK(callback(leaf,birch_entry,0),"rollback dependency");
 CHECK(!resume(1)&&ERR==1114&&caller(X86_LOAD25)&&virtual_pages141==baseline,"failed root");
 wide("MAPLE.DLL");
 start(X86_LOAD25,TEXT,0);
 CHECK(callback(leaf,birch_entry,1),"case");
 resume(1);
 CHECK(callback(root,maple_entry,1)&&resume(1)==root,"reload");
 wide("birch.dll");
 CHECK(start(X86_LOAD25,TEXT,0)==leaf&&caller(X86_LOAD25),"pin dependency");
 start(X86_FREE25,root,0);
 CHECK(callback(root,maple_entry,0)&&resume(0)==1&&caller(X86_FREE25)&&!*pte8(root,0)&&symbol(leaf,"AddLeaf")==leaf+birch_symbol,"retained");
 start(X86_FREE25,leaf,0);
 CHECK(callback(leaf,birch_entry,0)&&resume(0)==1&&virtual_pages141==baseline,"unpin");
 wide("MsVcRt.DlL");
 uint32_t crt=start(X86_LOAD25,TEXT,0);
 CHECK(crt&&caller(X86_LOAD25),"system wide");
 CHECK(!user8(TEXT,"msvcrt.dll",11,1)&&start(X86_LOAD_A36,TEXT,0)==crt,"system ansi");
 CHECK(symbol(crt,"malloc")==PE32_THUNKS1410+16*X86_MALLOC36,"delay malloc");
 CHECK(!symbol(crt,"Malloc")&&ERR==127&&!symbol(crt,"ExitProcess")&&ERR==127,"delay missing");
 CHECK(start(X86_FREE25,crt,0)==1&&symbol(crt,"free")==PE32_THUNKS1410+16*X86_CFREE36,"delay retain");
 CHECK(start(X86_FREE25,crt,0)==1&&!symbol(crt,"free")&&ERR==126,"delay release");
 CHECK(!start(X86_FREE25,crt,0)&&ERR==126,"delay stale");
 wide("KERNEL32.dll");
 uint32_t core=start(X86_LOAD25,TEXT,0);
 CHECK(core&&core!=crt&&symbol(core,"GetProcAddress")==PE32_THUNKS1410+16*X86_PROC25,"system core");
 CHECK(!symbol(core,"free")&&ERR==127&&start(X86_FREE25,core,0)==1,"system scope");
 puts("matched");return 0;
}
"""
mutants=[
 ("delay retain","++l->builtin_refs36[i];","l->builtin_refs36[i]=1;"),
 ("delay release","--l->builtin_refs36[k];",""),
 ("delay missing","return address?address:pe32_error1410(127,0);","return address?address:pe32_error1410(126,0);"),
 ("ANSI binding",'"LoadLibraryA"','"LoadLibraryZ"'),
 ("ANSI encoding","if((uint8_t)name[j]>=128)","if((uint8_t)name[j]==128)"),
 ("serialized","if(l&&l->busy)return pe32_error1410(170,0);","if(l&&l->busy)return pe32_error1410(87,0);"),
 ("missing export","return *target?0:127;","return *target?0:126;"),
 ("verify","if(v6_verify(m6_volume(),path))return 1117;",""),
 ("leaf relocation","value+=delta;","value+=delta+1;"),
 ("IAT","if(user8(base+iat,&target,sizeof(target),1))","if(user8(base+iat,&target,sizeof(target),0))"),
 ("protection","section->flags&0x20000000u?0:","section->flags&0x20000000u?NX:"),
 ("leaf attach","PE32_DLL_RETURN25,m->base,attach,0","PE32_DLL_RETURN25,m->base,0,0"),
 ("leaf attach","stack-=4;","stack-=8;"),
 ("root attach","if(!l->modules[i].attached)","if(!l->modules[i].attached&&j==0)"),
 ("return","l->loading?l->modules[l->root].base:1","l->loading?1:1"),
 ("unknown export","if(!equal8(symbol,name))","if(!pe32_name_equal1410(symbol,name))"),
 ("ANSI release","++l->modules[l->root].refs","l->modules[l->root].refs=1"),
 ("missing dependency","virtual_pages141-=pages;",""),
 ("failed leaf detach","m->attached=1;","m->attached=a[0]!=0;"),
 ("failed leaf","l->error=1114;","l->error=193;"),
 ("case","equal_utf8_143(name,len,tail+first,n)==1","len==n&&!memcmp(name,tail+first,n)"),
]
with tempfile.TemporaryDirectory() as tmp:
    import sys
    sys.path.insert(0,str(Path("tools/build").resolve()))
    import m14_controls
    m14_controls.prepare(tmp,m14_controls.pinned_tools())
    d=Path(tmp)
    oracle=fixtures(d)
    for i,(wanted,old,new) in enumerate([("matched",None,None)]+mutants):
        (d/"host.c").write_text(oracle+(replace(source,old,new) if old else source)+tests)
        exe=f"trial{i}.exe"
        subprocess.run(["clang","-D_CRT_SECURE_NO_WARNINGS","-Wall","-Wextra","-Werror","-Wno-unused-function","-Wno-unused-parameter","-Wno-missing-field-initializers","-O2","host.c","-o",exe],cwd=d,check=True)
        result=subprocess.run([str(d/exe)],cwd=d,text=True,capture_output=True,timeout=10)
        if result.returncode!=int(bool(i)) or result.stdout.strip()!=wanted:
            raise RuntimeError((i,wanted,result))
        print("detected" if i else "production",i,wanted,repr(old))




print("Validated DLL kind, sibling lookup, integrity errors, dependency binding, relocations, callbacks, rollback, reference accounting and cleanup.")
print("Pages, volume, path policy, thread identity, V6 verification response and DllMain returns simulated. No guest executed.")
