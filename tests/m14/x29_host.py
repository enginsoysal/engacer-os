"""X29 host test. Run with Python 3, Clang and lld-link from the source root.
Freshly built x86 DLLs are mapped as data. The RAM model covers regular app,
system and shared document paths. No guest CPU or storage-device execution.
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
        ('maple','__declspec(dllexport) int Blend(int x){return count-x;}')]:
        (d/(stem+'.c')).write_text('volatile int count=17; int __stdcall DllMain(void *m,unsigned n,void *v){count+=n;return 1;} '+body)
        subprocess.run(['clang','-target','i686-pc-windows-msvc','-O1','-c',stem+'.c'],cwd=d,check=True)
        subprocess.run(['lld-link','/dll','/machine:x86','/entry:DllMain@12','/nodefaultlib','/timestamp:0','/out:'+stem+'.dll',stem+'.o'],cwd=d,check=True)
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
static private_space142 space,*spaces142[]={&space};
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
#define A "/Applications/Windows/sample"
#define B "/Applications/Windows/sample2"
#define USER "/Users/Guest/Documents"
#define WOW "/System/SysWOW64"
#define SYS "/System/System32"
#define WIN "C:\\Windows\\System32\\"
#define EXPLICIT "C:\\Program Files\\Sample\\bin\\"
#define V6_ENTRIES 19
typedef struct {unsigned kind,size;char path[256];uint8_t data[65536];} v6_entry;
typedef struct {v6_entry entries[V6_ENTRIES];} v6_volume;
static v6_volume volume={.entries={
 {2,0,A "/bin"},{2,0,A WOW},{2,0,A SYS},{2,0,A "/System"},{2,0,USER},
 {1,0,A "/bin/Mix.dll"},{1,0,A WOW "/mix.DLL"},{1,0,A SYS "/mix.dll"},
 {1,0,A WOW "/fallback.dll"},{1,0,B WOW "/foreign.dll"},{1,0,B "/bin/foreign.dll"},
 {1,0,USER "/shared.dll"},{1,0,USER "/Letter 29.txt"},{2,0,B "/bin"},{2,0,B WOW},
 {1,0,A "/bin/invalid.dll"},{1,0,A WOW "/invalid.dll"},{0,0,A "/bin/MIX.DLL"},{1,0,A WOW "/caf\xc3\xa9.dll"}
}};
static unsigned denied,damaged,verifications;
static v6_volume *m6_volume(void){return &volume;}
static v6_entry *find8(const char *p){
 for(unsigned i=0;i<V6_ENTRIES;i++)if(volume.entries[i].kind&&equal8(volume.entries[i].path,p))return volume.entries+i;
 return NULL;
}
static int exact8(const char *p,unsigned off,void *buf,unsigned n){
 v6_entry *f=find8(p);
 if(!f||off>f->size||n>f->size-off)return 1;
 memcpy(buf,f->data+off,n);return 0;
}
static int v6_verify(v6_volume *v,const char *path){++verifications;return v!=&volume||damaged;}
static int path8(const char *path,unsigned write){return !denied&&!write&&(prefix8(path,input8.product_root)||prefix8(path,input8.user_root));}
static int init(v6_entry *f,const char *name){
 FILE *fp=fopen(name,"rb");
 if(!fp)return 1;
 f->size=(unsigned)fread(f->data,1,sizeof(f->data),fp);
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

source+=dll[:dll.index('/* Retain dependencies')].replace('__asm__ volatile("invlpg (%0)"::"r"(va):"memory");','')
checks=r"""
#define CHECK(exp,message) do{if(!(exp)){puts(message);return 1;}}while(0)
static unsigned resolves(const char *p,const char *expected){
 w8_path_result143 out;
 return !path_text26(p,0,&out,0)&&equal8(out.native,expected);
}
int main(void){
 loader25 table={0};
 unsigned sibling,system,found,extra;
 for(unsigned i=0;i<V6_ENTRIES;i++)if(volume.entries[i].kind==1&&i!=15){
  CHECK(!init(volume.entries+i,i==5?"birch.dll":"maple.dll"),"fixture bytes");
 }
 CHECK(resolves(WIN "Mix.dll",A SYS "/mix.dll"),"amd64 system");
 CHECK(resolves("C:\\Windows\\SysWOW64\\mix.dll",A WOW "/mix.DLL"),"amd64 explicit");
 CHECK(resolves(EXPLICIT "mix.dll",A "/bin/Mix.dll"),"app alias");
 CHECK(resolves("Letter 29.txt",USER "/Letter 29.txt"),"amd64 document");
 space.compat_x86=1;
 CHECK(resolves(WIN "MIX.DLL",A WOW "/mix.DLL"),"i386 system");
 CHECK(resolves("C:/Windows/SysWOW64/mix.dll",A WOW "/mix.DLL"),"i386 alias");
 CHECK(resolves(EXPLICIT "MIX.DLL",A "/bin/Mix.dll"),"i386 app alias");
 CHECK(resolves("letter 29.TXT",USER "/Letter 29.txt"),"i386 document");
 denied=1;
 CHECK(!resolves("Letter 29.txt",USER "/Letter 29.txt"),"document grant");
 denied=0;
 CHECK(load25(&table,"missing.dll",&found)==126,"missing");
 CHECK(load25(&table,"foreign.dll",&found)==126&&load25(&table,WIN "foreign.dll",&found)==126,"other app");
 CHECK(load25(&table,"C:\\Users\\Guest\\Documents\\shared.dll",&found)==5,"document is not a private DLL");
 CHECK(load25(&table,"C:\\Program Files\\Sample2\\bin\\foreign.dll",&found)==5,"foreign path");
 CHECK(load25(&table,"invalid.dll",&found)==193,"malformed sibling");
 damaged=1;
 CHECK(load25(&table,"mix.dll",&found)==1117,"storage failure");
 damaged=0;
 CHECK(!load25(&table,"MiX.dll",&sibling)&&equal8(table.modules[sibling].path,A "/bin/Mix.dll"),"sibling first");
 module25 *a=&table.modules[sibling];
 CHECK(export25(a,"AddLeaf")==a->base+birch_symbol&&!export25(a,"Blend"),"sibling export");
 CHECK(!load25(&table,WIN "mix.dll",&system)&&system!=sibling&&equal8(table.modules[system].path,A WOW "/mix.DLL"),"qualified system");
 module25 *b=&table.modules[system];
 CHECK(export25(b,"Blend")==b->base+maple_symbol&&!export25(b,"AddLeaf"),"system export");
 unsigned before=verifications;
 CHECK(!load25(&table,"C:\\Windows\\SysWOW64\\MiX.dll",&found)&&found==system&&verifications==before,"system cache");
 CHECK(!load25(&table,EXPLICIT "mix.dll",&found)&&found==sibling&&verifications==before,"sibling cache");
 denied=1;
 CHECK(load25(&table,"mix.dll",&found)==5&&load25(&table,WIN "mix.dll",&found)==5,"cache respects grants");
 denied=0;
 a->binding=1;
 CHECK(load25(&table,"mix.dll",&found)==193,"pending binding");
 a->binding=0;
 volume.entries[17].kind=1;
 CHECK(load25(&table,"mix.dll",&found)==123,"ambiguous sibling");
 volume.entries[17].kind=0;
 CHECK(!load25(&table,"fallback.dll",&extra)&&equal8(table.modules[extra].path,A WOW "/fallback.dll"),"fallback");
 CHECK(!load25(&table,WIN "mix.dll",&found)&&found==system,"full cache");
 CHECK(load25(&table,WIN "caf\xc3\x89.dll",&found)==8,"capacity");
 char path[256];
 CHECK(!module_path29(&table,WIN "caf\xc3\x89.dll",1,path)&&equal8(path,A WOW "/caf\xc3\xa9.dll"),"unicode path");
 copy8(input8.source,B "/bin/tool.exe",256);
 CHECK(load25(&table,"mix.dll",&found)==5&&load25(&table,WIN "mix.dll",&found)==5,"source scope");
 copy8(input8.product_root,B,256);
 CHECK(resolves("Letter 29.txt",USER "/Letter 29.txt"),"other app document");
 CHECK(!module_path29(&table,"foreign.dll",0,path)&&equal8(path,B "/bin/foreign.dll"),"other sibling");
 CHECK(!module_path29(&table,WIN "foreign.dll",1,path)&&equal8(path,B WOW "/foreign.dll"),"other view");
 CHECK(load25(&table,"mix.dll",&found)==8,"distinct cache key");
 for(unsigned i=0;i<3;i++)unmap25(table.modules+i);
 CHECK(!virtual_pages141,"unmap");
 loader25 second={0};
 CHECK(!load25(&second,"foreign.dll",&found)&&equal8(second.modules[found].path,B "/bin/foreign.dll"),"other app loads its own DLL");
 CHECK(load25(&second,"mix.dll",&found)==126,"no sibling across apps");
 unmap25(second.modules);
 puts("matched");return 0;
}
"""
mutations=[
 ("amd64 system",'(i||compat_x86)?','(1)?'),
 ("amd64 explicit",'(i||compat_x86)?','(compat_x86)?'),
 ("app alias",'root=ctx->product;', 'root=ctx->user;'),
 ("amd64 document",'root=ctx->user;', 'root=ctx->product;'),
 ("i386 system",'(i||compat_x86)?','(i)?'),
 ("document grant",'if(!(flags&2)&&!path8(result->native,0))return -5;',''),
 ("missing",'if(!file)return 126;', 'if(!file)return 0;'),
 ("document is not a private DLL",'if(!prefix8(resolved.native,input8.product_root))return 5;', ''),
 ("malformed sibling",'if(find8(path))return 0;\n }\n if(!qualified&&!(search&0x800)', 'if(find8(path)&&find8(path)->size)return 0;\n }\n if(!qualified&&!(search&0x800)'),
 ("storage failure",'if(v6_verify(m6_volume(),path))return 1117;', ''),
 ("malformed sibling",'if(find8(path))return 0;\n }\n if(!qualified&&!(search&0x800)', 'if(0)return 0;\n }\n if(!qualified&&!(search&0x800)'),
 ("qualified system",'if(equal8(m->path,path)){','if(1){'),
 ("system cache",'if(equal8(m->path,path)){','if(0){'),
 ("cache respects grants",'||!path8(path,0))return 5;\n  if(find8(path))return 0;\n }\n if(!qualified&&!(search&0x800)',')return 5;\n  if(find8(path))return 0;\n }\n if(!qualified&&!(search&0x800)'),
 ("pending binding",'if(m->binding)return 193;', ''),
 ("ambiguous sibling",'if(matches>1)return 123;',''),
 ("fallback",'if(find8(path))return 0;\n }\n if(!qualified&&!(search&0x800)','return 0;\n }\n if(!qualified&&!(search&0x800)'),
 ("full cache",'if(equal8(m->path,path)){','if(l->count<3&&equal8(m->path,path)){'),
 ("source scope",'||!prefix8(input8.source,input8.product_root))return 5;',')return 5;'),
 ("unmap",'virtual_pages141-=pages;', '')
]
with tempfile.TemporaryDirectory() as tmp:
    import sys
    sys.path.insert(0,str(Path("tools/build").resolve()))
    import m14_controls
    m14_controls.prepare(tmp,m14_controls.pinned_tools())
    d=Path(tmp)
    checks=fixtures(d)+checks
    for i,(wanted,old,new) in enumerate([("matched",None,None)]+mutations):
        body=replace(source,old,new) if old else source
        (d/"host.c").write_text(body+checks,encoding="utf-8")
        exe=f"test{i}.exe"
        subprocess.run(["clang","-D_CRT_SECURE_NO_WARNINGS","-std=c11","-Werror","-O1","host.c","-o",exe],cwd=d,check=True)
        result=subprocess.run([str(d/exe)],cwd=d,text=True,capture_output=True,timeout=10)
        if result.returncode!=int(bool(i)) or result.stdout.strip()!=wanted:
            raise RuntimeError((i,wanted,result))
        print("detected" if i else "production",i,wanted,repr(old),flush=True)
print("Compiled production path policy, PE32 mapping, cache and export handling. RAM fixture simulates volume, page tables, permission checks and I/O. No CPU execution of mapped DLLs, DllMain callbacks, real disk or x64 loader here.")
