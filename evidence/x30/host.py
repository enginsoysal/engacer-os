"""X30. Run with Python 3 and Clang from the source root.
Exercises HKLM in the production registry dispatcher. V6, pages and user
memory are modelled in RAM. The independent guest trial covers real I/O.
"""
from pathlib import Path
import tempfile, hashlib, subprocess

def read(path):
    data=Path(path).read_bytes()
    print(path,hashlib.sha256(data).hexdigest())
    return data.decode().replace('\r\n','\n')

def part(text,start,end):
    return text[text.index(start):text.index(end,text.index(start))]

proc=read('kernel/windows8/process.c')
reg=read('kernel/windows8/registry143.inc')
for f in ['include/engine/sha256.h','include/engine/winproduct147.h','include/engine/windows8.h','runtime/sha256.c']:
    read(f)
src=r"""
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stddef.h>
#include "engine/sha256.h"
#include "engine/winproduct147.h"
#define ENGINE_M14
#include "engine/windows8.h"
#define A WIN_PRODUCT_BASE147 "{A23B657D-838B-4C9B-8F9D-386E50C1A76B}"
#define B WIN_PRODUCT_BASE147 "{B23B657D-838B-4C9B-8F9D-386E50C1A76B}"
#define V6_ENTRIES 64
typedef struct {unsigned kind,size; char path[256]; uint8_t bytes[4096];} v6_entry;
typedef struct {v6_entry entries[V6_ENTRIES];} v6_volume;
static v6_volume disk;
static v6_volume *m6_volume(void){return &disk;}
static unsigned active_space142,registry_resident143,failwrite;
static struct {char user_root[256],product_root[256];} input8={"/Users/Guest",A};
static uint64_t page_alloc(void){return (uintptr_t)malloc(4096);}
static void page_free(uint64_t a){free((void*)(uintptr_t)a);}
static void group_peak142(void){}
static uint64_t now8(void){return 12345;}
static int user8(uint64_t a,void *data,unsigned n,unsigned write){
 if(!a)return 1;
 if(write)memcpy((void*)(uintptr_t)a,data,n);else memcpy(data,(void*)(uintptr_t)a,n);
 return 0;
}
static v6_entry *find8(const char *p){
 for(unsigned i=0;i<V6_ENTRIES;i++)if(disk.entries[i].kind&&!strcmp(disk.entries[i].path,p))return disk.entries+i;
 return NULL;
}
#define memory_source8 0
static int v6_put(v6_volume *v,const char *p,unsigned n,unsigned unused,const void *data){
 if(failwrite||n>4096||strlen(p)>255)return 1;
 v6_entry *entry=find8(p);
 if(!entry)for(unsigned i=0;i<V6_ENTRIES;i++)if(!v->entries[i].kind){entry=v->entries+i;break;}
 if(!entry)return 1;
 strcpy(entry->path,p);entry->kind=1;entry->size=n;
 if(n)memcpy(entry->bytes,data,n);
 return 0;
}
static int v6_mkdir(v6_volume *v,const char *p){
 if(v6_put(v,p,0,0,NULL))return 1;
 find8(p)->kind=2;return 0;
}
static int v6_verify(v6_volume *v,const char *p){return !find8(p);}
static int v6_read(v6_volume *v,const char *p,unsigned off,void *data,unsigned n,unsigned *got){
 v6_entry *entry=find8(p);
 if(!entry||off>entry->size||n>entry->size-off)return 1;
 memcpy(data,entry->bytes+off,n);*got=n;return 0;
}
static int v6_remove(v6_volume *v,const char *p){v6_entry *e=find8(p);if(!e)return 1;e->kind=0;return 0;}
static int v6_remove_registry_key1412(v6_volume *v,const char *p){
 for(unsigned i=0;i<V6_ENTRIES;i++)if(!strncmp(v->entries[i].path,p,strlen(p)))v->entries[i].kind=0;
 return 0;
}
static unsigned setup_scope_active1412(void){return 0;}
static void setup_stage_root1412(char *out){abort();}
static unsigned app_generation1410(const char *p,unsigned reserve,uint64_t *v){
 if(reserve||(strcmp(p,A)&&strcmp(p,B)))return 1;
 *v=!strcmp(p,A)?19:23;return 0;
}
"""
src+=part(proc,'static unsigned terminated142(const char*s,unsigned cap){','static int prefix8(')+part(proc,'static int prefix8(','\n')+'\n'
src+=part(proc,'typedef struct {unsigned live,generation,object,access;} registry_cap143;','\n')+'\n'
src+=r"""
typedef struct {
 char named_owner1410[256],app_id1410[39];uint64_t app_generation1410;
 unsigned install_authority147,app_admission1410,compat_x86,exe_context148;
 registry_cap143 registry_handles[32];
} private_space142;
static private_space142 app[3],*spaces142[]={app,app+1,app+2};
#define CURRENT (*spaces142[active_space142])
#define W8_NAMED_OWNER CURRENT.named_owner1410
"""
src+=part(proc,'static void hash_app_owner1412(','typedef struct')
src+=part(proc,'static unsigned app_owner_root1412(','\nstatic unsigned device_space_installation_current')
src+=part(proc,'static unsigned app_context_matches1410(','static int equal8')
src+=read('kernel/windows8/unicode143.inc').replace('#include "unicode-table143.inc"',read('kernel/windows8/unicode-table143.inc'))
src+=part(read('kernel/windows8/path-core143.inc'),'static unsigned path_length143(','static unsigned path_prefix143(')
src+=part(read('kernel/windows8/path143.inc'),'static unsigned path_user_string143(','/* Reconstruct')
src+=read('kernel/windows8/protected143.inc')
src+=reg[:reg.index('static unsigned registry_profile_key1411(')]
src+='static unsigned registry_profile_key1411(const char *key){return 0;}\n'
src+=part(reg,'#else\n#define registry_owner147()', 'static unsigned registry_child143(')
src+=part(reg,'static unsigned registry_delete_key143(','#include "registry-info148.inc"')
src+=r"""
#define registry_profile_value1411(...) (abort(),1)
#define registry_info148(...) (abort(),1)
#define registry_enum143(...) (abort(),1)
"""
src+=part(reg,'static int64_t registry_request1410(','static int64_t registry_syscall143(')
tests=r"""
#define CHECK(exp,msg) do{if(!(exp)){puts(msg);return 1;}}while(0)
#define KEY L"Software\\Views"
#define CHILD L"Nested"
#define FULL L"Software\\Views\\Nested"
#define HKLM UINT64_C(0x80000002)
#define HKCU UINT64_C(0x80000001)
#define V32 0x200u
#define V64 0x100u
#define ALL 0x10007u
#define READ 1u
static int open_key(uint64_t root,const wchar_t *name,unsigned access,unsigned create,uint64_t *handle){
 w8_registry_request143 req={.root=root,.name=(uintptr_t)name,.access=access};
 w8_registry_result143 result={0};
 int status=(int)registry_request1410(create?2:1,req,&result);
 *handle=result.handle;return status;
}
static int value(uint64_t key,unsigned op,unsigned access,unsigned *data){
 w8_registry_request143 req={.root=key,.name=(uintptr_t)L"SharedName",.access=access,
    .data=(uintptr_t)data,.bytes=4,.type=4};
 w8_registry_result143 result={0};
 int status=(int)registry_request1410(op,req,&result);
 if(!status&&op==4&&(result.type!=4||result.bytes!=4))return -13;
 return status;
}
static int matches(uint64_t handle,unsigned expected){
 unsigned out=0;
 return !value(handle,4,0,&out)&&out==expected;
}
static registry_object143 *object(uint64_t h){
 int n=registry_slot143(h);if(n<0)abort();
 return registry_objects143[CURRENT.registry_handles[n].object];
}
static void select_app(unsigned index,unsigned compat,unsigned install){
 active_space142=index;
 copy8(input8.product_root,index==2?B:A,sizeof(input8.product_root));
 CURRENT.app_generation1410=index==2?23:19;
 CURRENT.app_admission1410=install?W8_INSTALL:W8_RUN;
 CURRENT.install_authority147=install;
 CURRENT.compat_x86=compat;
 init_app_owner1410(&CURRENT,input8.product_root,input8.user_root);
}
int main(void){
 uint64_t p32,p64,h32,h64,key,sub,cu;
 unsigned v32=0x9ae21f63,v64=0xfde32491,other=0x3c77a98b;
 CHECK(!protected_prepare143(A)&&!protected_prepare143(B),"roots");
 select_app(0,0,1);
 CHECK(open_key(HKLM,KEY,V32|V64|READ,0,&key)==-87&&!key,"conflicting flags");
 CHECK(!open_key(HKLM,KEY,ALL,1,&p64)&&equal8(object(p64)->record.user,"/Machine/64"),"amd64 default");
 CHECK(!open_key(HKLM,KEY,V32|ALL,1,&p32)&&equal8(object(p32)->record.user,"/Machine/32"),"amd64 explicit");
 CHECK(!open_key(p64,CHILD,V32|ALL,1,&h32)&&equal8(object(h32)->record.user,"/Machine/32"),"opposite create");
 CHECK(!value(h32,3,0,&v32),"write32");
 CHECK(!open_key(p32,CHILD,V64|ALL,1,&h64)&&equal8(object(h64)->record.user,"/Machine/64"),"opposite create64");
 CHECK(!value(h64,3,0,&v64),"write64");
 CHECK(strcmp(object(h64)->directory,object(h32)->directory)&&prefix8(object(h64)->directory,A)&&prefix8(object(h32)->directory,A),"distinct backing");
 CHECK(matches(h64,v64)&&matches(h32,v32),"interleaved handles");
 CHECK(!open_key(p64,CHILD,READ,0,&sub)&&matches(sub,v64),"unchanged parent");
 CHECK(value(h64,4,V32,&other)==-50,"value override");
 CHECK(!open_key(HKCU,KEY,ALL,1,&cu),"HKCU");
 CHECK(open_key(HKCU,KEY,V32|READ,0,&key)==-50,"HKCU direct flag");
 CHECK(open_key(cu,CHILD,V64|READ,1,&key)==-50,"HKCU relative flag");
 CHECK(open_key(p64,CHILD,READ|V32|V64,0,&key)==-87,"relative conflict");
 CHECK(!open_key(p64,CHILD,READ|V32,0,&key)&&matches(key,v32),"opposite open");
 CHECK(open_key(key,L"",V64|2,0,&sub)==-5,"access ceiling");
 CHECK(open_key(key,L"Absent",V64|READ,1,&sub)==-5,"parent create grant");
 CHECK(value(key,3,0,&other)==-5,"read only");
 failwrite=1;
 CHECK(value(h64,3,0,&other)==-1117,"storage failure");
 failwrite=0;
 CHECK(matches(h64,v64),"preserve old value");
 CHECK(!registry_close143(key)&&open_key(key,L"",V64|READ,0,&sub)==-6,"closed");
 select_app(2,1,1);
 CHECK(open_key(HKLM,FULL,READ|V32,0,&key)==-2&&open_key(HKLM,FULL,READ|V64,0,&key)==-2,"other app");
 CHECK(value(h32,4,0,&other)==-6,"foreign handle");
 CHECK(!open_key(HKLM,FULL,ALL,1,&key)&&!value(key,3,0,&other)&&matches(key,other),"other app owns data");
 CHECK(prefix8(object(key)->directory,B),"owner root");
 unsigned slot=h32&31;
 registry_cap143 saved=CURRENT.registry_handles[slot];
 CURRENT.registry_handles[slot]=app[0].registry_handles[slot];
 CHECK(registry_slot143(h32)<0,"capability owner");
 CURRENT.registry_handles[slot]=saved;
 registry_release143();
 select_app(0,0,1);registry_release143();
 CHECK(!registry_resident143,"release");
 select_app(1,1,0);
 CHECK(!open_key(HKLM,FULL,READ,0,&h32)&&matches(h32,v32),"x86 default");
 CHECK(!open_key(UINT64_C(0xffffffff80000002),FULL,V64|READ,0,&h64)&&matches(h64,v64),"x86 explicit");
 CHECK(!open_key(HKLM,KEY,V64|READ,0,&p64)&&!open_key(p64,CHILD,V32|READ,0,&key)&&matches(key,v32),"reader relative");
 CHECK(open_key(HKLM,FULL,2|V64,0,&key)==-5,"reader write grant");
 CHECK(open_key(HKLM,FULL,READ|V64,1,&key)==-5,"reader create");
 CHECK(value(h32,3,0,&other)==-5,"reader set");
 registry_release143();
 select_app(0,0,1);
 CHECK(!open_key(HKLM,KEY,ALL,0,&p64)&&!open_key(p64,CHILD,V32|READ,0,&h32),"delete setup");
 w8_registry_request143 request={.root=p64,.name=(uintptr_t)CHILD,.access=V32};
 CHECK(!registry_request1410(10,request,0),"relative delete");
 CHECK(value(h32,4,0,&other)==-1018,"deleted handle");
 CHECK(!open_key(HKLM,FULL,READ,0,&h64)&&matches(h64,v64),"surviving view");
 CHECK(open_key(HKLM,FULL,READ|V32,0,&key)==-2,"deleted view");
 registry_release143();
 select_app(2,0,0);
 CHECK(!open_key(HKLM,FULL,READ|V32,0,&key)&&matches(key,other),"surviving owner");
 registry_release143();
 CHECK(!registry_resident143,"cleanup");
 puts("matched");return 0;
}
"""
mutations=[
 ("conflicting flags","if(flags==0x300u)return -87;",""),
 ("amd64 default","compat_x86?2:1","compat_x86?2:2"),
 ("amd64 explicit","flags==0x200u?2","flags==0x200u?1"),
 ("opposite create","registry_machine147=requested;","registry_machine147=1;"),
 ("opposite create64","registry_machine147=requested;","registry_machine147=2;"),
 ("unchanged parent","if(equal8(owner,\"/Machine/64\"))registry_machine147=1;","if(equal8(owner,\"/Machine/64\"))registry_machine147=2;"),
 ("value override","operation!=1&&operation!=2&&operation!=10","operation!=1&&operation!=2&&operation!=10&&operation!=4"),
 ("HKCU direct flag","if(requested)return -50;",""),
 ("HKCU relative flag","if(!registry_machine147||(operation!=1","if((operation!=1"),
 ("opposite open","registry_machine147=requested;","if(operation!=1)registry_machine147=requested;"),
 ("access ceiling","(access&~cap->access)","0"),
 ("parent create grant","(create&&!(cap->access&4))","0"),
 ("read only","if(!(cap->access&(operation==4?1u:2u)))return -5;",""),
 ("storage failure","memory_source8,value))error=1117;","memory_source8,value))error=13;"),
 ("closed","&&cap->live&&cap->generation","&&cap->generation"),
 ("other app","path_append143(out,\"/.Engacer/Registry/\",256);","copy8(out,A \"/.Engacer/Registry/\",256);"),
 ("capability owner","return object&&equal8(object->app_owner,W8_NAMED_OWNER);","return object!=0;"),
 ("x86 default","compat_x86?2:1","compat_x86?1:1"),
 ("x86 explicit","registry_machine147=requested?requested:","registry_machine147=requested==2?requested:"),
 ("reader write grant","((operation==1)&&(request.access&~0x20019u))","0"),
 ("reader create","operation==2||operation==3||operation==6","operation==3||operation==6"),
 ("relative delete","operation!=1&&operation!=2&&operation!=10","operation!=1&&operation!=2"),
 ("deleted handle","object->deleted=1;","object->deleted=0;")
]
with tempfile.TemporaryDirectory() as tmp:
    d=Path(tmp)
    for i,(wanted,old,new) in enumerate([("matched",None,None)]+mutations):
        if old and src.count(old)!=1:
            raise ValueError((old,src.count(old)))
        body=src.replace(old,new) if old else src
        (d/"host.c").write_text(body+tests,encoding="utf-8")
        exe=f"test{i}.exe"
        subprocess.run(["clang","-D_CRT_SECURE_NO_WARNINGS","-std=c11","-Werror","-O1","host.c",str(Path('runtime/sha256.c').resolve()),"-I",str(Path("include").resolve()),"-o",exe],cwd=d,check=True)
        result=subprocess.run([str(d/exe)],cwd=d,text=True,capture_output=True,timeout=10)
        if result.returncode!=int(bool(i)) or result.stdout.strip()!=wanted:
            raise RuntimeError((i,wanted,result))
        print("detected" if i else "production",i,wanted,repr(old),flush=True)
print("Compiled production registry requests, machine view choice, owner paths, identity checks and value records. Simulated V6 volume, pages, user memory and generation store. No guest boot, hardware or disk I/O. Profile and setup redirection excluded.")
