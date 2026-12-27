"""X35. Run python host.py from the source checkout with Clang.
Compiled generation allocator, dispatch guard, file open/read and registry
using real V6 on a RAM disk. Simulated user memory, metadata, file path grants and processes.
Replays same-root replacement by removing and recreating the app tree in V6;
no installer or guest is launched. Only marked C fragments are mutated.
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
files=read("kernel/windows8/files143.inc")
for f in ['include/engine/storage/volume6.h','kernel/storage/volume6.c','include/engine/sha256.h','include/engine/winproduct147.h','include/engine/windows8.h','runtime/sha256.c']:
    read(f)
src=r"""
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stddef.h>
#include "engine/sha256.h"
#include "engine/winproduct147.h"

#include "engine/windows8.h"
#define A WIN_PRODUCT_BASE147 "{A23B657D-838B-4C9B-8F9D-386E50C1A76B}"
#define B WIN_PRODUCT_BASE147 "{B23B657D-838B-4C9B-8F9D-386E50C1A76B}"
#include <engine/storage/volume6.h>
#define ROOT A
#define RECORD "/Data/Windows/InstallGenerations/{A23B657D-838B-4C9B-8F9D-386E50C1A76B}"
#define PAGE 4096
#define BLOCKS 2048
static unsigned char disk[BLOCKS*PAGE],io8[PAGE];
static v6_volume vol;
#define m6_volume() (&vol)
static unsigned fail_write,write_errors,readback,injected;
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
static unsigned active_space142;
static unsigned registry_resident143,file_resident143;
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
 for(unsigned i=0;i<V6_ENTRIES;i++)if(vol.entries[i].kind&&!strcmp(vol.entries[i].path,p))return vol.entries+i;
 return NULL;
}
static unsigned setup_scope_active1412(void){return 0;}
static void setup_stage_root1412(char *out){abort();}
"""
src+=part(proc,'static unsigned exact8(const char*p,','\n')+'\n'
src+=part(proc,'static unsigned memory_source8(void*','\n')+'\n'
src+=part(proc,'typedef struct {char path[256];uint64_t position,size;', '\n')+'\n'
src+=part(proc,'static unsigned terminated142(const char*s,unsigned cap){','static int prefix8(')+part(proc,'static int prefix8(','\n')+'\n'
src+=part(proc,'typedef struct {unsigned live,generation,object,access;} registry_cap143;','\n')+'\n'
src+=r"""
typedef struct {
 char named_owner1410[256],app_id1410[39];uint64_t app_generation1410;
 unsigned install_authority147,app_admission1410,compat_x86,exe_context148;
 registry_cap143 registry_handles[32];file8 files[32];
} private_space142;
static private_space142 app[3],*spaces142[]={app,app+1,app+2};
#define CURRENT (*spaces142[active_space142])
#define W8_NAMED_OWNER CURRENT.named_owner1410
"""
src+=part(proc,'static void hash_app_owner1412(','typedef struct')
src+=part(proc,'static unsigned app_owner_root1412(','\nstatic unsigned device_space_installation_current')
src+=part(proc,'static unsigned app_generation1410(const char *root,unsigned reserve,','static int equal8')
src+=read('kernel/windows8/unicode143.inc').replace('#include "unicode-table143.inc"',read('kernel/windows8/unicode-table143.inc'))
src+=part(read('kernel/windows8/path-core143.inc'),'static unsigned path_length143(','static unsigned path_prefix143(')
src+=part(read('kernel/windows8/path143.inc'),'static unsigned path_user_string143(','/* Reconstruct')
src+=read('kernel/windows8/protected143.inc')
src+=r"""
static unsigned write_then_fault(v6_volume*v,const char*s,unsigned bytes,v6_source source,void*data){
 unsigned rc=v6_put(v,s,bytes,source,data);
 if(rc||!readback||strcmp(s,RECORD))return rc;
 unsigned fault=readback;readback=0;injected++;
 if(fault==1){uint64_t wrong=53;if(v6_put(v,s,8,memory_source8,&wrong))abort();}
 if(fault==2)find8(s)->crc^=1;
 if(fault==3){if(v6_remove(v,s))abort();}
 if(fault==4){if(v6_put(v,s,4,source,data))abort();}
 return rc;
}
#define v6_put write_then_fault
"""
src+=part(proc,'static unsigned app_generation1410(const char *root, unsigned reserve,','#include "stage18.inc"')
src+='#undef v6_put\n'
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
src+=reg[reg.index('static int64_t registry_syscall143('):]
src+=r"""
#define SPACES142 3
#define files8 CURRENT.files
typedef struct {uint64_t times[3];unsigned attributes;} file_metadata143;
#define metadata_load143(p,k,m) 0
#define metadata_default143(...) abort()
#define metadata_scope148(...) 0
#define file_modified143(...) abort()
#define file_flush143(...) (abort(),1)
#define exe_image_pinned148(...) 0
#define path_content1410(p) prefix8(p,input8.product_root)
#define path8(p,w) prefix8(p,input8.product_root)
#define metadata_remove143(p) 0

"""
src+=files[:files.index('static unsigned file_flush_metadata143')]
src+='static void file_refresh_waits143(void){}\n'
CLOSE=part(files,'static unsigned close8(', 'static void file_release143(')
src+=part(files,'static uint64_t file_installation35(','#ifdef ENGINE_M14\nstatic void file_inherit1411')
src+=CLOSE
src+=part(files,'static int64_t file_read143(','static int64_t file_write143(')
src+=part(proc,'static int64_t dispatch8(trap_frame*f){',' /* A DPC')
src+='#endif\n uint64_t a=f->rdi,b=f->rsi,c=f->rdx,d=f->r10,e=f->r8;\n switch(f->rax){\n'
for action in ['REGISTRY143','FILE_OPEN143']:
    src+=part(proc,' case W8_SYS_'+action+':','\n')+'\n'
src+=' case W8_SYS_FILE_OP143:{'+part(proc,'int slot=file_handle143(a);if(slot<0)return -6;file8*grant=', 'case 2:return d>4096')+'default:abort();}}\n default:abort();}}\n'
tests=r"""
#define CHECK(x,msg) do{if(!(x)){puts(msg);return 1;}}while(0)
#define KEY L"Software\\SamePath"
#define HKLM UINT64_C(0x80000002)
typedef struct {uint64_t file,key;} handles;
static handles ids[3];
static unsigned larger;
static void select_app(unsigned slot){
 active_space142=slot;
 strcpy(input8.product_root,slot==1?B:A);
}
static int regop(unsigned op,w8_registry_request143 *r){
 trap_frame f={.rax=W8_SYS_REGISTRY143,.rdi=op,.rsi=(uintptr_t)r};
 return (int)dispatch8(&f);
}
static int stage_app(unsigned index,unsigned value){
 select_app(index);
 if(protected_prepare143(input8.product_root))return 1;
 if(app_generation1410(input8.product_root,1,&CURRENT.app_generation1410))return 2;
 CURRENT.app_admission1410=W8_INSTALL;CURRENT.install_authority147=1;
 init_app_owner1410(&CURRENT,input8.product_root,input8.user_root);
 w8_registry_result143 rr={0};
 w8_registry_request143 r={.root=HKLM,.name=(uintptr_t)KEY,.access=7,.result=(uintptr_t)&rr};
 if(regop(2,&r))return 3;
 r=(w8_registry_request143){.root=rr.handle,.name=(uintptr_t)L"Marker",.data=(uintptr_t)&value,.type=4,.bytes=4};
 if(regop(3,&r)||regop(5,&r))return 4;
 CURRENT.app_admission1410=W8_RUN;CURRENT.install_authority147=0;
 r=(w8_registry_request143){.root=HKLM,.name=(uintptr_t)KEY,.access=1,.result=(uintptr_t)&rr};
 if(regop(1,&r))return 5;
 ids[index].key=rr.handle;
 w8_file_request143 open={.access=1,.share=7,.creation=3};
 strcpy(open.path,input8.product_root);strcat(open.path,"/fixture.bin");
 uint64_t data=(uint64_t)value+((uint64_t)0xfadced32<<32);
 if(v6_put(&vol,open.path,index==2&&larger?8:4,memory_source8,&data))return 6;
 trap_frame f={.rax=W8_SYS_FILE_OPEN143,.rdi=(uintptr_t)&open};
 ids[index].file=dispatch8(&f);
 return file_handle143(ids[index].file)<0?7:0;
}
static int readfile(unsigned i,unsigned*out){
 select_app(i);
 trap_frame f={.rax=W8_SYS_FILE_OP143,.rdi=ids[i].file,.rsi=1,.rdx=(uintptr_t)out,.r10=i==2&&larger?8:4};
 return (int)dispatch8(&f);
}
static int readreg(unsigned i,unsigned*out){
 select_app(i);
 w8_registry_request143 r={.root=ids[i].key,.name=(uintptr_t)L"Marker",.data=(uintptr_t)out,.type=4,.bytes=4};
 return regop(4,&r);
}
static int run(unsigned c){
 uint64_t n=0;injected=0;
 attach();CHECK(!v6_format(&vol),"format");
 if(c&&c<8){
  CHECK(!app_generation1410(A,1,&n)&&n==1,"first");
  readback=c<=4?c:0;fail_write=c==5;
  if(c==6||c==7){
   uint64_t x=c==6?UINT64_MAX:0;
   CHECK(!v6_put(&vol,RECORD,8,memory_source8,&x),"seed");
  }
  unsigned status=app_generation1410(A,1,&n);
  if(c<=4)CHECK(status==V6_IO&&n==1&&injected==1,c==1?"mismatch":c==2?"checksum":c==3?"missing":"record size");
  if(c==5){
   CHECK(status==V6_IO&&write_errors==1&&n==1,"write failure");
   attach();CHECK(!v6_mount(&vol)&&!app_generation1410(A,0,&n)&&n==1,"retained");
  }
  if(c==6)CHECK(status==V6_FULL,"overflow");
  if(c==7)CHECK(status==V6_INVALID,"zero");
  return 0;
 }
 larger=c==8;
 const unsigned one=0xa51c9e45,two=0x51672a07,other=0xee3d2869;
 unsigned x=0,y=0;
 CHECK(!stage_app(0,one)&&app[0].app_generation1410==1,"install");
 CHECK(!stage_app(1,other)&&app[1].app_generation1410==1,"B identity");
 CHECK(readfile(0,&x)==4&&x==one&&!readreg(0,&y)&&y==one,"old valid");
 CHECK(readfile(1,&x)==4&&x==other&&!readreg(1,&y)&&y==other,"B valid");
 app[0].files[ids[0].file&31].position=app[1].files[ids[1].file&31].position=0;
 int64_t pending=-1;
 if(c==9){
  select_app(0);
  CHECK(!v6_put(&vol,A "/pending.bin",4,memory_source8,(void*)&one),"delete fixture");
  pending=file_open143(A "/pending.bin",5,7,3,0x04000000u,0);
  CHECK(pending>=0&&file_objects143[files8[pending].object]->delete_pending,"old pending");
 }
 CHECK(!v6_remove_tree11(&vol,A)&&find8(RECORD)&&find8(B),"remove");
 CHECK(!stage_app(2,two)&&app[2].app_generation1410==2,"reinstall");
 CHECK(strcmp(app[0].named_owner1410,app[2].named_owner1410)&&!strcmp(app[0].app_id1410,app[2].app_id1410),"owner generation");
 attach();CHECK(!v6_mount(&vol)&&!app_generation1410(A,0,&n)&&n==2,"remount");
 x=y=0x420f1212;
 CHECK(readfile(0,&x)==-5&&x==0x420f1212,"stale file");
 CHECK(readreg(0,&y)==-5&&y==0x420f1212,"stale registry");
 if(larger){
  uint64_t big=0,raw=0;unsigned size=0;
  CHECK(!v6_read(&vol,A "/fixture.bin",0,&raw,8,&size)&&size==8&&raw==UINT64_C(0xfadced3251672a07),"raw disk");
  CHECK(readfile(2,(unsigned*)&big)==8&&big==raw,"larger replacement");
 }else CHECK(readfile(2,&x)==4&&x==two,"new file");
 if(c==9){
  CHECK(!v6_put(&vol,A "/pending.bin",4,memory_source8,(void*)&two),"delete replacement");
  select_app(0);
  CHECK(close8((unsigned)pending,0)==5&&!files8[pending].live,"stale close");
  attach();CHECK(!v6_mount(&vol)&&!exact8(A "/pending.bin",0,&x,4)&&x==two,"stale deletion");
  select_app(2);
  int64_t fresh=file_open143(A "/pending.bin",5,7,3,0x04000000u,0);
  CHECK(fresh>=0&&!close8((unsigned)fresh,0)&&!find8(A "/pending.bin"),"current deletion");
 }
 CHECK(!readreg(2,&y)&&y==two,"new registry");
 CHECK(readfile(1,&x)==4&&x==other&&!readreg(1,&y)&&y==other,"B retained");
 select_app(2);CHECK(file_handle143(ids[0].file)<0&&registry_slot143(ids[0].key)<0,"old numeric handles");
 return 0;
}
int main(int argc,char**argv){
 int test=argc>1?atoi(argv[1]):-1;
 if(test>=0){if(run(test))return 1;}
 else for(unsigned i=0;i<8;i++)if(run(i))return 1;
 puts("matched");return 0;
}
"""
mutations=[
 (1,"mismatch","stored!=next","0"),
 (2,"checksum","v6_verify(m6_volume(),path)||exact8(path,0,&stored,sizeof(stored))","exact8(path,0,&stored,sizeof(stored))"),
 (3,"missing","if(!entry||entry->kind!=1||entry->size!=sizeof(stored)||","if(!entry)return V6_OK;\n if(entry->kind!=1||entry->size!=sizeof(stored)||"),
 (4,"record size","entry->size!=sizeof(stored)||","entry->size!=sizeof(stored))return V6_OK;\n if("),
 (5,"write failure","&next);\n if(status)return status;","&next);\n if(status)return V6_OK;"),
 (6,"overflow","if(*generation==UINT64_MAX)return V6_FULL;",""),
 (7,"zero","!*generation))return V6_INVALID;","0))return V6_INVALID;"),
 (0,"install","*generation=stored;",""),
 (0,"owner generation","engine_sha256_update(&hash,&generation,sizeof(generation));",""),
 (0,"stale file","generation==space->app_generation1410&&",""),
 (0,"stale registry","f->rax!=W8_SYS_EXIT&&f->rax!=W8_SYS_THREAD_EXIT","f->rax!=W8_SYS_REGISTRY143&&f->rax!=W8_SYS_THREAD_EXIT"),
 (0,"old numeric handles","&&files8[slot].generation==((handle&0x0fffffffu)>>5)",""),
 (8,"larger replacement","(!installation||installation==object->installation)","1"),
 (9,"stale close","value->installation=file_installation35(path);",""),
 (9,"stale deletion","if(!stale&&value->delete_pending&&value->existed)","if(value->delete_pending&&value->existed)"),
 (9,"stale close","||!app_context_current1410(spaces142[active_space142]);",";"),
 (9,"current deletion","if(!stale&&value->delete_pending&&value->existed)","if(0)"),
]
with tempfile.TemporaryDirectory() as tmp:
    d=Path(tmp)
    base=["clang","-D_CRT_SECURE_NO_WARNINGS","-std=c11","-Werror","-DENGINE_M7","-DENGINE_M8","-DENGINE_M11","-DENGINE_M14","-I",str(Path("include").resolve())]
    for f in ["kernel/storage/volume6.c","runtime/sha256.c"]:
        subprocess.run(base+["-O2","-c",str(Path(f).resolve()),"-o",Path(f).stem+".obj"],cwd=d,check=True)
    for i,(case,wanted,old,new) in enumerate([(-1,"matched",None,None)]+mutations):
        if old and src.count(old)!=1:
            raise ValueError((old,src.count(old)))
        body=src.replace(old,new) if old else src
        (d/"host.c").write_text(body+tests,encoding="utf-8")
        exe=f"test{i}.exe"
        subprocess.run(base+["-O0","host.c","volume6.obj","sha256.obj","-o",exe],cwd=d,check=True)
        for test in ([-1,8,9] if not i else [case]):
            result=subprocess.run([str(d/exe),str(test)],cwd=d,text=True,capture_output=True,timeout=90)
            if result.returncode!=int(bool(i)) or result.stdout.strip()!=wanted:
                raise RuntimeError((i,wanted,result))
            print("detected" if i else "production",i,test,wanted,repr(old),flush=True)
print("Ten cases on real V6 with simulated processes. Same ID, same path, same and larger replacement, stale vs current deferred deletion. Stale file and registry denied (-5), fresh handles read new data, B preserved. Replaced on-disk generation, corrupted, absent and short records, failed write, overflow and zero covered. No guest or installer execution.")
