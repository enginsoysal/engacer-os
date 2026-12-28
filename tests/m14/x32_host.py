"""X32 independent host test. Run python host.py from the source root with clang.
Compiles the i386 gate up to and including GetTempPathW, ANSI env lookup,
path policy, grants and identity checks. Simulates guest memory and storage.
"""
from pathlib import Path
import tempfile, hashlib, subprocess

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
console=read(k/'pe32_console26.inc')
access=read(k/'path-access147.inc')
paths=read(k/'path143.inc')
protected=read(k/'protected143.inc')
core=read(k/'path-core143.inc')
for f in ['unicode143.inc','unicode-table143.inc']:
    read(k/f)
for f in ['wintxn147.h','winproduct147.h','windows8.h']:
    read('include/engine/'+f)
read('runtime/sha256.c')
src=r"""
#define ENGINE_M14
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <engine/windows8.h>
#include <engine/wintxn147.h>
#define V6_ENTRIES 24
#define A "{A23B657D-838B-4C9B-8F9D-386E50C1A76B}"
#define B "{82EE43FD-C760-4C42-BD13-8AFFB53879B8}"
#define USER "/Users/Guest"
typedef struct {char path[256];unsigned kind,size;} v6_entry;
typedef struct {v6_entry entries[V6_ENTRIES];} v6_volume;
static v6_volume vol={.entries={{WIN_PRODUCT_BASE147 A,2},{WIN_PRODUCT_BASE147 B,2},{USER,2},{USER "/Documents",2}}};
#define m6_volume() (&vol)
static v6_entry *find8(const char*s){
 for(int i=0;i<V6_ENTRIES;i++)if(vol.entries[i].kind&&!strcmp(s,vol.entries[i].path))return vol.entries+i;
 return NULL;
}
static unsigned prepared;
static unsigned protected_prepare143(const char*s){
 for(int i=0;i<V6_ENTRIES;i++)if(!vol.entries[i].kind){
  v6_entry *e=vol.entries+i;strcpy(e->path,s);e->kind=2;prepared++;return 0;
 }
 abort();
}
static w8_mailbox input8={.user_root=USER,.product_root=WIN_PRODUCT_BASE147 A,.windows_root="C:\\Program Files\\Acme",.command=W8_RUN};
typedef struct {char *cwd36;unsigned seal_mask36,compat_x86,compat_error[1],app_admission1410,install_authority147,setup_published1412;
 char named_owner1410[65],app_id1410[39],setup_id1412[33];uint64_t app_generation1410;} private_space142;
static private_space142 space={.compat_x86=1,.app_admission1410=W8_RUN,.named_owner1410="tester",.app_id1410=A,.app_generation1410=31},*spaces142[]={&space};
static unsigned current142,active_space142;
static unsigned app_generation1410(const char*s,unsigned x,uint64_t*out){
 if(!find8(s))return 1;
 *out=!strcmp(s,WIN_PRODUCT_BASE147 A)?31:45;return 0;
}
static unsigned char ram[16384];
static int user_access142(uint64_t a,unsigned n,int mode){return a&&n<sizeof ram&&a<=sizeof ram-n;}
static int user8(uint64_t a,void *v,unsigned n,int write){
 if(!user_access142(a,n,0))return 1;
 if(write)memcpy(ram+a,v,n);else memcpy(v,ram+a,n);
 return 0;
}
#define installer_user_grant147(p,x) 0
#define bootstrap_file_grant1412(p) 0

static unsigned fault;
static void finish8(unsigned code){fault=code;}
#define pe32_finish_filter1410(...) (abort(),0)
#define pe32_dll25(...) (abort(),0)
#define pe32_pipe28(...) (abort(),0)
#define pe32_spawn27(...) (abort(),0)
"""
src+=part(proc,'static unsigned length8(','static void group_peak142')
src+=part(proc,'static unsigned string8(', '\n')+'\n'
src+=part(proc,'static unsigned app_context_matches1410(','static unsigned installer_remove_authority1410(')
src+=part(proc,'static unsigned setup_scope_active1412(void){','#endif')
src+=part(proc,'static unsigned setup_published_scope1412(void){','#endif')
src+=part(protected,'static void protected_hash143(const char','\n')+'\n'
src+=access+'\n'+core+'\n'
src+=part(paths,'static unsigned path_user_string143','static int64_t path_user_resolve1410')
src+=part(api,'#define PE32_THUNKS1410','static unsigned pe32_string25')
src+=part(calls,'static unsigned pe32_error1410','#include')
src+=part(console,'static unsigned pe32_env_lookup32','static uint32_t clamp26')
# Execute the actual dispatch checks and TempPath branch. Unexpected calls abort.
src+=part(calls,'static uint32_t dispatch_pe321410',' if(api>=X86_SCALE36')
src+=part(calls,' if(api==X86_TEMP32||',' if(api==X86_SETDIR_W36')+' abort();}\n'
tests=r"""
#define CHECK(x,msg) do{if(!(x)){puts(msg);return 1;}}while(0)
#define ENV(s) do{input8.environment=4096;input8.environment_bytes=sizeof(u##s);memcpy(ram+4096,u##s,sizeof(u##s));}while(0)
#define BASE "C:\\Users\\Guest"
#define TEMP BASE "\\AppData\\Temp"
#define ERR space.compat_error[0]
static unsigned temp(unsigned capacity,unsigned out){
 uint32_t args[]={capacity,out};memcpy(ram+128,args,sizeof(args));fault=ERR=0;
 trap_frame frame={.cs=0x3b,.rax=PE32_GATE_FIRST1410+X86_TEMP32,.rip=PE32_THUNKS1410+16*X86_TEMP32+7,.rsp=124};
 return dispatch_pe321410(&frame);
}
static unsigned narrow_temp(unsigned cap,unsigned out){
 uint32_t a[]={cap,out};memcpy(ram+128,a,sizeof(a));fault=ERR=0;
 trap_frame frame={.cs=0x3b,.rax=PE32_GATE_FIRST1410+X86_TEMP_A36,.rip=PE32_THUNKS1410+16*X86_TEMP_A36+7,.rsp=124};
 return dispatch_pe321410(&frame);
}
static unsigned expect(const void*s,unsigned bytes){
 memset(ram+512,0x55,1024);
 return temp(bytes/2,512)==bytes/2-1&&!memcmp(ram+512,s,bytes)&&ram[512+bytes]==0x55&&!fault;
}
#define EXPECT(s) expect(u##s,sizeof(u##s))
int main(void){
 CHECK(!strcmp(pe32_kernel1410[X86_TEMP32].name,"GetTempPathW")&&pe32_kernel1410[X86_TEMP32].arguments==2,"import");
 space.app_generation1410=29;
 CHECK(!temp(300,512)&&fault==0xc0000005u,"stale identity");
 space.app_generation1410=31;space.named_owner1410[0]=0;
 CHECK(!temp(300,512)&&fault==0xc0000005u,"missing owner");
 strcpy(space.named_owner1410,"tester");strcpy(space.app_id1410,B);
 CHECK(!temp(300,512)&&fault==0xc0000005u,"wrong app");
 strcpy(space.app_id1410,A);
 CHECK(EXPECT("C:\\Users\\Guest\\AppData\\Temp\\")&&!prepared,"default");
 unsigned n=strlen(TEMP "\\");
 CHECK(temp(0,0)==n+1,"size query");
 memset(ram+512,0x55,1024);
 CHECK(temp(n,512)==n+1&&ram[512]==0x55,"short buffer");
 CHECK(!temp(256,0)&&ERR==87,"null buffer");
 CHECK(!temp(256,sizeof(ram)-2)&&ERR==998,"inaccessible output");
 ENV("USERPROFILE=C:\\Owner\0Temp=C:\\Other\0tmpx=C:\\NotThis\0tMp=C:\\Caf\u00e9\\\0");
 CHECK(EXPECT("C:\\Caf\u00e9\\"),"TMP priority");
 const char utf8[]="C:\\Caf\xc3\xa9\\";
 memset(ram+512,0x55,64);
 CHECK(narrow_temp(0,0)==sizeof(utf8),"narrow bytes");
 CHECK(narrow_temp(sizeof(utf8)-1,512)==sizeof(utf8)&&ram[512]==0x55,"narrow short");
 CHECK(narrow_temp(sizeof(utf8),512)==sizeof(utf8)-1&&!memcmp(ram+512,utf8,sizeof(utf8))&&ram[512+sizeof(utf8)]==0x55,"narrow written");
 ENV("TMP=\0TEMP=C:\\Folder\\Sub\\..\\A\0USERPROFILE=C:\\Owner\0");
 CHECK(EXPECT("C:\\Folder\\A\\"),"TEMP normalization");
 ENV("USERPROFILE=C:\\Owner\0");
 CHECK(EXPECT("C:\\Owner\\"),"profile fallback");
 ENV("TEMP=C:\\Users\\Guest\\AppData\\Temp\\Handoff\0myvar=Fi=le\0");
 CHECK(EXPECT("C:\\Users\\Guest\\AppData\\Temp\\Handoff\\"),"override");
 strcpy((char*)ram+300,"MYVAR");uint32_t a[]={300,600,5};
 CHECK(environment26(a)==6,"ANSI size");
 a[2]=6;CHECK(environment26(a)==5&&!strcmp((char*)ram+600,"Fi=le"),"ANSI value");
 strcpy((char*)ram+300,"MY");CHECK(!environment26(a)&&ERR==203,"ANSI missing");
 ENV("TMP=bad");
 input8.environment_bytes-=2;
 CHECK(!temp(300,512)&&ERR==998,"unterminated");
 ENV("TMP=C:\\x\0");input8.environment=sizeof(ram)-1;
 CHECK(!temp(300,512)&&ERR==998,"unreadable environment");
 input8.environment=input8.environment_bytes=0;
 CHECK(!prepared,"query only");
 w8_path_result143 p={0};
 CHECK(!path_text26(TEMP "\\handoff.bin",0,&p,0)&&path8(p.native,1)&&prepared==1,"private open");
 char first[256];strcpy(first,p.native);
 CHECK(!strcmp(first,WIN_PRODUCT_BASE147 A "/.Engacer/Temp/__PROFILE__/handoff.bin"),"private root");
 space.compat_x86=0;
 CHECK(!path_text26(TEMP "\\handoff.bin",0,&p,0)&&!strcmp(first,p.native)&&path8(p.native,1),"same app x64");
 space.compat_x86=1;
 strcpy(input8.product_root,WIN_PRODUCT_BASE147 B);strcpy(space.app_id1410,B);space.app_generation1410=45;
 CHECK(EXPECT("C:\\Users\\Guest\\AppData\\Temp\\")&&!path8(first,0)&&!path8(first,1),"foreign denied");
 CHECK(!path_text26(TEMP "\\handoff.bin",0,&p,0)&&strcmp(first,p.native)&&prefix8(p.native,WIN_PRODUCT_BASE147 B)&&path8(p.native,1),"second app");
 strcpy(input8.product_root,WIN_PRODUCT_BASE147 A);strcpy(space.app_id1410,A);space.app_generation1410=31;
 strcpy(input8.user_root,"/Users/Other");
 CHECK(!path8(first,0)&&!path8(first,1)&&EXPECT("C:\\Users\\Other\\AppData\\Temp\\"),"other user");
 puts("matched");return 0;
}
""".replace("__PROFILE__",hashlib.sha256(b"/Users/Guest").hexdigest()[:32])
mutations=[
 ("import",'"GetTempPathW",2','"GetTempPathW",1'),
 ("stale identity","generation==space->app_generation1410","1"),
 ("missing owner","space->named_owner1410[0]&&",""),
 ("wrong app","root,sizeof(root),space->app_id1410","root,sizeof(root),A"),
 ("default","if(api==X86_TEMP32||api==X86_TEMP_A36)return pe32_temp32(args,api==X86_TEMP_A36);","if(api==X86_TEMP32)return pe32_error1410(50,0);"),
 ("size query","if(args[0]<=n)return n+1;","if(args[0]<=n)return n;"),
 ("short buffer","if(args[0]<=n)return n+1;","if(args[0]<n)return n+1;"),
 ("null buffer","if(args[0]&&!args[1])","if(0)"),
 ("inaccessible output","2*(n+1),1)?pe32_error1410(998,0):n","2*(n+1),1)?n:n"),
 ("narrow bytes","if(args[0]<=bytes)return bytes+1;","if(args[0]<=bytes)return bytes;"),
 ("narrow short","if(args[0]<=bytes)return bytes+1;","if(args[0]<bytes)return bytes+1;"),
 ("narrow written","user8(args[1],path,bytes+1,1)","user8(args[1],path,bytes,1)"),
 ("TMP priority",'"TMP","TEMP"','"TEMP","TMP"'),
 ("TEMP normalization","(!error&&size==1)","0"),
 ("profile fallback",'"USERPROFILE"','"USR"'),
 ("ANSI size","if(a[2]<size)return size;","if(a[2]<size)return size-1;"),
 ("ANSI value","pe32_error1410(0,size-1)","pe32_error1410(0,size)"),
 ("ANSI missing","if(error)return pe32_error1410(error,0);\n uint16_t c;","if(error)return pe32_error1410(2,0);\n uint16_t c;"),
 ("unterminated","if(off>=units||user8","if(user8"),
 ("private root",'app_work_root1411("Temp/",temporary)','app_work_root1411("Assembly/",temporary)'),
 ("foreign denied","if(!app_temp_enabled1410()||!prefix8(path,input8.product_root))return 0;","if(!app_temp_enabled1410()||!prefix8(path,input8.product_root))return 1;"),
 ("other user","return prefix8(path,directory);","return 1;"),
]
with tempfile.TemporaryDirectory() as tmp:
    d=Path(tmp)
    for i,(wanted,old,new) in enumerate([("matched",None,None)]+mutations):
        if old and src.count(old)!=1:
            raise ValueError((old,src.count(old)))
        body=src.replace(old,new) if old else src
        (d/"host.c").write_text(body+tests,encoding="utf-8")
        exe=f"test{i}.exe"
        subprocess.run(["clang","-D_CRT_SECURE_NO_WARNINGS","-std=c11","-Werror","-O0","host.c","-I",str(k.resolve()),str(Path('runtime/sha256.c').resolve()),"-I",str(Path("include").resolve()),"-o",exe],cwd=d,check=True)
        result=subprocess.run([str(d/exe)],cwd=d,text=True,capture_output=True,timeout=10)
        if result.returncode!=int(bool(i)) or result.stdout.strip()!=wanted:
            raise RuntimeError((i,wanted,result))
        print("detected" if i else "production",i,wanted,repr(old),flush=True)
print("Compiled i386 gate and import entry, TEMP and ANSI lookups, path policy, grants and identity checks. Simulated user memory, generation store and V6 volume. No guest or disk execution.")
