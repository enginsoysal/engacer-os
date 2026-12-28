"""From repo root: python evidence/x27/host.py. Requires Clang.
Compiles production launch, path and handle code against a RAM fixture.
No child executes here. QEMU separately tests the actual loader and scheduler.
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
ops=read(k/'process142.inc')
paths=read(k/'path143.inc')
api=read(k/'pe32_apis1410.inc')
header=read('include/engine/windows8.h')
for f in ['unicode143.inc','unicode-table143.inc','path-core143.inc']:
    read(k/f)
source=r'''
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#define ENGINE_M14
#define W8_CREATE_FLAGS147 0x0c000424u
#define W8_MSIEXEC1412 "/tools/msiexec.exe"
#define W8_PE_IMAGE_MAX 0x4000000
#define W8_MAILBOX 50000
#define W8_PROFILE_EXE148 1
#define W8_RUN 1
#define W8_INSTALL 2
#define SPACES142 4
#define V6_ENTRIES 12
typedef struct {char path[256];unsigned kind,size;} v6_entry;
static struct {v6_entry entries[V6_ENTRIES];} vol={.entries={
 {"/Apps/Fixture",2},{"/Apps/Fixture/bin",2},{"/Apps/Fixture/bin/test child.exe",1,512},
 {"/Apps/Fixture/bin/small.exe",1,512},{"/Users/Guest/Documents",2},
 {"/Users/Guest/Documents/Work space",2},{"/Apps/Fixture/bin/other.exe",1,512}
}};
#define m6_volume() (&vol)
static const v6_entry *find8(const char*s){
 for(unsigned i=0;i<V6_ENTRIES;i++)if(vol.entries[i].kind&&!strcmp(s,vol.entries[i].path))return vol.entries+i;
 return NULL;
}
static uint8_t ram[65536],image[512];
static int user_access142(uint64_t a,unsigned n,int mode){return a&&n<sizeof ram&&a<=sizeof ram-n;}
static int user8(uint64_t a,void *v,unsigned n,int write){
 if(!user_access142(a,n,0))return 1;
 if(write)memcpy(ram+a,v,n);else memcpy(v,ram+a,n);
 return 0;
}
static int exact8(const char*s,unsigned at,void*p,unsigned n){
 if(at+n>sizeof image)return 1;
 memcpy(p,image+at,n);return 0;
}
static void put16(unsigned i,unsigned v){image[i]=v; image[i+1]=v>>8;}
static void pe(int small){
 memset(image,0,sizeof image);
 memcpy(image,"MZ",2);image[60]=80;memcpy(image+80,"PE",2);
 put16(84,small?0x14c:0x8664);put16(100,224);put16(104,small?0x10b:0x20b);put16(172,3);
}
typedef int engine_sha256_context;
'''
source+=part(proc,'static unsigned terminated142','static void group_peak142')
source+=part(proc,'typedef struct {unsigned live,generation,object,kind,access;','} process_object142;')+'} process_object142;\n'
source+=part(header,'#define W8_WAIT_PROCESS32','} w8_process_request;')+'} w8_process_request;\n'
source+='\n'.join(l for l in header.splitlines() if l.endswith(('} w8_process_result;','} w8_path_result143;')))+'\n'
source+=part(api,'#define PE32_GATE_FIRST1410','static unsigned pe32_string25')
source+=r'''
typedef struct {
 char user_root[256],product_root[256],windows_root[256],source[256],startup_directory[256];
 unsigned command,process_id,environment,environment_bytes,startup_flags147,std_handles147[6],error_mode148,reserved147,profile147;
} box;
typedef struct {
 box input; char *cwd36; process_handle142 handles[32];
 unsigned compat_x86,object,app_admission1410,exe_context148,install_authority147,image_pin148;
 char service_name1411[256];
 struct {unsigned type,state;} service_status1411;
} space;
static space parent={.input={"/Users/Guest","/Apps/Fixture","C:\\Program Files\\Fixture","/Apps/Fixture/bin/root.exe","",0,120},.object=31},child;
static space *spaces142[SPACES142]={&parent};
static unsigned active_space142,group142[4],leader142[4],process_id142=501,process_handle_generation142=0x456789;
static process_object142 process_objects142[32];
#define input8 (spaces142[active_space142]->input)
#define path8(p,f) (prefix8(p,"/Apps/Fixture")||prefix8(p,"/Users/Guest"))
#define path_content1410(p) path8(p,0)
#define app_temp_enabled1410() 0
#define app_data_enabled261207() 0
#define app_work_root1411(...) ((void)0)
#define setup_scope_active1412() 0
#define setup_stage_root1412(...) ((void)0)
#define protected_prepare143(...) 50
#define app_work_grant1411(...) 0
#include "path-core143.inc"
'''
source+=part(read('include/engine/winpipe147.h'),'#define WPIPE_TAG147 ','#define WPIPE_TAG_MASK147')
source+=part(paths,'static unsigned path_user_string143','#ifdef ENGINE_M14\nstatic int64_t path_ansi_mode36')
source+=part(ops,'static int new_process_object142','#ifdef ENGINE_M14')
source+=part(ops,'static int64_t process_status142','static int choose_space142')
source+=part(ops,'static unsigned child_image142','static unsigned environment_validate143')
source+=r'''
#define helper_admit19(...) 0
#define bundle_installer_path1412(...) 0
#define bootstrap_msi_scope1412(...) 50
#define environment_validate143(...) 0
typedef int win_pe32_image1410;
#define pe32_parse_file1410(...) 1
#define installer_authority147() 0
#define process_service_name1411(...) 50
#define process_service_find1411(...) 0
#define exe_hash_file148(...) 50
#define usage_failure(...) ((void)0)
#define engine_sha256_init(...) ((void)0)
typedef struct {unsigned type,state;} w8_service_status1411;
#define pipe_inherit147(...) 0
#define sync_inherit1411(...) ((void)0)
#define file_inherit1411(...) ((void)0)
#define environment_copy143(...) 0
#define args_environment36() 0 /* guest vectors checked in QEMU */
#define end_space142(...) ((void)0)
#define serial_text(...) ((void)0)
#define serial_hex(...) ((void)0)
static struct {unsigned status,state;} info8;
static w8_process_request seen;
static unsigned starts;
static int start_space142(unsigned op,const char *s,int a,int b,const char *arg,unsigned slot,
 unsigned object,w8_process_request *r,space *caller,unsigned compat,int flags){
 seen=*r; starts++; active_space142=slot; spaces142[slot]=&child;
 child.object=object;child.compat_x86=compat;child.input=caller->input;
 copy8(child.input.startup_directory,r->directory,256);
 process_objects142[object].live=1; process_objects142[object].primary_id=811;
 return 0;
}
'''
source=source.replace('struct {unsigned type,state;} service_status1411;', 'w8_service_status1411 service_status1411;')
typ='typedef struct {unsigned type,state;} w8_service_status1411;\n'
source=typ+source.replace(typ,'')
source+=part(ops,'static int64_t launch_process27','static unsigned migrate_registry1410').rsplit('#ifdef ENGINE_M14',1)[0]
source+=r'''
typedef int trap_frame;
typedef struct {unsigned wait_count,wait_all,alertable;uint64_t wait_handles[1];} thread142;
static thread142 threads142[1];
static unsigned current142,error_code;
static unsigned pe32_error1410(unsigned e,unsigned value){error_code=e;return value;}
static int64_t finish_wait142(trap_frame*f,thread142*t,unsigned timeout){
 if(timeout||t->wait_count!=1||t->alertable||t->wait_all)return -87;
 uint64_t token=t->wait_handles[0];
 if((token>>29)!=12)return -6;
 return process_status142(token&0xffffffffu,0,0)==259?258:0;
}
'''
source+=read(k/'pe32_process27.inc')
checks=r'''
#define CHECK(v,msg) do{if(!(v)){puts(msg);return 1;}}while(0)
static uint32_t word(unsigned addr){uint32_t val;memcpy(&val,ram+addr,4);return val;}
static void wide(unsigned a,const char *s){while(*s){ram[a++]=*s++;ram[a++]=0;}ram[a]=ram[a+1]=0;}
int main(void){
 uint32_t args[10]={0,100,0,0,0,0,0,1000,2000,3000};
 const char *line="  \"TeSt ChIlD.exe\" \"one two\" \"\" end";
 pe(0);parent.compat_x86=1;
 CHECK(pe32_kernel1410[X86_CREATE_PROCESS27].arguments==10,"stdcall");
 wide(100,line); wide(1000,"C:\\Users\\Guest\\Documents\\Work space");
 ram[2000]=68;
 CHECK(pe32_spawn27(args,0)==1,"spawn");
 CHECK(!strcmp(seen.command,line),"quoted command");
 CHECK(!strcmp(seen.directory,"/Users/Guest/Documents/Work space"),"explicit directory");
 CHECK(!strcmp(seen.source,"/Apps/Fixture/bin/test child.exe"),"sibling lookup");
 CHECK(!child.compat_x86&&starts==1,"x86 to amd64");
 CHECK(word(3008)==501&&word(3012)==811&&process_objects142[0].parent_pid==120,"process tree");
 uint32_t process=word(3000),thread=word(3004),call[2]={process,0};
 CHECK(process!=thread&&thread&&process,"distinct handles");
 CHECK(pe32_process_handle27(NULL,X86_WAIT24,call)==258,"wait pending");
 call[1]=3200;
 CHECK(pe32_process_handle27(NULL,X86_EXIT_CODE27,call)&&word(3200)==259,"still active");
 call[0]=thread;
 CHECK(!pe32_process_handle27(NULL,X86_EXIT_CODE27,call)&&error_code==6,"wrong kind");
 process_objects142[0].live=0;process_objects142[0].code=0xcafef00d;
 process_objects142[0].primary_done=1;process_objects142[0].primary_code=40;
 CHECK(pe32_process_handle27(NULL,X86_STATUS24,call)&&word(3200)==40,"thread code");
 CHECK(pe32_process_handle27(NULL,X86_CLOSE_HANDLE1410,call),"close thread");
 call[0]=process;call[1]=0;
 CHECK(pe32_process_handle27(NULL,X86_WAIT24,call)==0,"wait signaled");
 call[1]=3200;
 CHECK(pe32_process_handle27(NULL,X86_EXIT_CODE27,call)&&word(3200)==0xcafef00d,"exit code");
 CHECK(pe32_process_handle27(NULL,X86_CLOSE_HANDLE1410,call),"close process");
 CHECK(!pe32_process_handle27(NULL,X86_CLOSE_HANDLE1410,call)&&error_code==6,"double close");
 active_space142=1;
 uint32_t out[2]={0,0};
 const char *cwd="C:\\Users\\Guest\\Documents\\Work space";
 wide(4100,cwd);
 CHECK(pe32_directory27(out)==strlen(cwd)+1,"directory size");
 out[0]=256;out[1]=3500;
 CHECK(pe32_directory27(out)==strlen(cwd)&&!memcmp(ram+3500,ram+4100,(strlen(cwd)+1)*2),"directory view");
 w8_path_result143 path;
 CHECK(!path_text26("result.bin",0,&path,0)&&!strcmp(path.native,"/Users/Guest/Documents/Work space/result.bin"),"relative output");
 child.cwd36="C:\\Users\\Guest\\Documents";
 CHECK(!path_text26("result.bin",0,&path,0)&&!strcmp(path.native,"/Users/Guest/Documents/result.bin"),"changed directory");
 child.cwd36=NULL;
 active_space142=0;spaces142[1]=NULL;
 memset(ram+3000,0xff,16);wide(100,"absent.exe");
 CHECK(!pe32_spawn27(args,0)&&error_code==2&&starts==1,"missing child");
 CHECK(!word(3000)&&!word(3004)&&!word(3008)&&!word(3012),"clear handles");
 wide(100,"\"unterminated");CHECK(!pe32_spawn27(args,0)&&error_code==87,"unclosed quote");
 wide(100,"other");wide(1000,"C:\\Users\\Guest\\Documents\\absent");
 CHECK(!pe32_spawn27(args,0)&&error_code==3&&starts==1,"missing directory");
 args[7]=0;args[5]=1;
 CHECK(!pe32_spawn27(args,0)&&error_code==50,"flags rejected");
 args[5]=0;args[4]=1; strcpy(parent.input.startup_directory,"/Apps/Fixture/bin");
 CHECK(pe32_spawn27(args,0)==1&&seen.inherit147&&!strcmp(seen.source,"/Apps/Fixture/bin/other.exe")&&!strcmp(seen.directory,"/Apps/Fixture/bin"),"inherited directory");
 CHECK(!pe32_process_handle27(NULL,X86_EXIT_CODE27,call)&&error_code==6,"old generation");
 parent.compat_x86=0;pe(1);
 w8_process_request req={.source="/Apps/Fixture/bin/small.exe",.command="small.exe \"example arg\"",.directory="/Users/Guest/Documents"};
 memcpy(ram+6000,&req,sizeof(req));
 CHECK(!create_process142(6000,9000,0,0)&&child.compat_x86&&starts==3,"amd64 to x86");
 CHECK(!strcmp(seen.command,req.command)&&!strcmp(seen.directory,req.directory),"amd64 request");
 CHECK(word(9016)==503&&word(9020)==811&&word(9000)&&word(9008),"amd64 result");
 strcpy(req.source,"/Apps/Fixture/bin/missing.exe");memcpy(ram+6000,&req,sizeof(req));
 CHECK(create_process142(6000,9000,0,0)==-2&&!word(9000)&&!word(9008)&&starts==3,"amd64 missing");
 char text36[16];memcpy(ram+100,"A\xc3\xa9",4);
 CHECK(!process_text36(1,100,text36,sizeof(text36))&&!strcmp(text36,"A\xc3\xa9"),"narrow text");
 CHECK(process_text36(1,100,text36,3)==206,"narrow overflow");
 ram[101]=0xff;
 CHECK(process_text36(1,100,text36,sizeof(text36))==1113,"narrow malformed");
 puts("matched");return 0;
}
'''
mutations=[
 ("narrow malformed","if(!decode_utf8_143(text,n,&pos,&cp))return 1113;","if(!decode_utf8_143(text,n,&pos,&cp))return 0;"),
 ("narrow overflow","if(n==cap)return 206;","if(n==cap)return 0;"),
 ("stdcall",'{"CreateProcessW",10','{"CreateProcessW",9'),
 ("quoted command",'status=launch_process27(request,&child','request.command[0]=0;status=launch_process27(request,&child'),
 ("explicit directory",'copy8(request.directory,path.native','copy8(request.directory,"/Users/Guest/Documents"'),
 ("x86 to amd64",'spaces142[caller],compat_x86,0','spaces142[caller],1,0'),
 ("process tree",'parent_pid=spaces142[caller]->input.process_id','parent_pid=0'),
 ("distinct handles",'child.thread&','child.process&'),
 ("wait pending",'t->wait_handles[0]=W8_WAIT_PROCESS32|handle','t->wait_handles[0]=handle'),
 ("wait pending",'t->wait_handles[0]=W8_WAIT_PROCESS32|handle','t->wait_handles[0]=token'),
 ("wait pending",'t->wait_count=1','t->wait_count=0'),
 ("still active",'uint32_t active=259','uint32_t active=0'),
 ("wrong kind",'if(required&&kind!=required)','if(0)'),
 ("thread code",'o->code:o->primary_code','o->code:o->code'),
 ("exit code",'o->code:o->primary_code','0:o->primary_code'),
 ("directory size",'if(args[0]<=n)return n+1;','if(args[0]<=n)return n;'),
 ("directory view",'out[n]=0;\n return user8(args[1]', 'out[n]=0;out[1]=0;\n return user8(args[1]'),
 ("changed directory","if(current)return path_copy143","if(0&&current)return path_copy143"),
 ("relative output",'else error=startup_path27(&context,cwd,sizeof(cwd));',r'else error=path_copy143(cwd,"C:\\Users\\Guest\\Documents",sizeof(cwd));'),
 ("missing child",'if(!e||e->kind!=1)return 2;', 'if(!e||e->kind!=1)return 5;'),
 ("clear handles",'uint32_t result[4]={0}', 'uint32_t result[4]={42}'),
 ("unclosed quote",'if(!n||(quoted&&!*line))','if(!n)'),
 ("missing directory",'if(!directory||directory->kind!=2)return -3;', 'if(!directory||directory->kind!=2)return -2;'),
 ("flags rejected",'a[3]||a[5]||a[6]','a[3]||a[6]'),
 ("inherited directory",'request.inherit147=!!a[4]','request.inherit147=0'),
 ("old generation",'h->live&&h->generation==((handle&UINT64_C(0x1fffffff))>>6)','h->live'),
 ("amd64 to x86",'compat_x86=1;error=0;', 'compat_x86=0;error=0;'),
 ("amd64 missing",'if(status)return status;\n return user8(result_address','if(status)return 0;\n return user8(result_address')
]
with tempfile.TemporaryDirectory() as tmp:
    d=Path(tmp)
    for i,(wanted,old,new) in enumerate([("matched",None,None)]+mutations):
        if old and source.count(old)!=1:
            raise ValueError((old,source.count(old)))
        (d/"host.c").write_text((source.replace(old,new) if old else source)+checks,encoding="utf-8")
        exe=f"test{i}.exe"
        subprocess.run(["clang","-D_CRT_SECURE_NO_WARNINGS","-I",str(k.resolve()),"-std=c11","-Werror","-O1","host.c","-o",exe],cwd=d,check=True)
        result=subprocess.run([str(d/exe)],cwd=d,text=True,capture_output=True,timeout=10)
        if result.returncode!=int(bool(i)) or result.stdout.strip()!=wanted:
            raise RuntimeError((i,wanted,result))
        print("detected" if i else "production",i,wanted,repr(old),flush=True)
print("Compiled production paths, launch dispatch and handle logic. RAM fixture simulates user memory, volume, child startup, permission checks, environment, secondary PE validation and wait completion. No guest execution.")

