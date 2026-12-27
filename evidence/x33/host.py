"""X33. Run python host.py from the source checkout with Clang.
Actual repair/update orchestration, journal, kernel maintenance and V6 volume.
Controlled CAB member instead of decompression. RAM disk, synthetic mailbox,
controlled open/close, capacity, caller permissions and fault injection.
"""
from pathlib import Path
import tempfile, hashlib, subprocess

def read(name):
    p=Path(name)
    print(p.as_posix(),hashlib.sha256(p.read_bytes()).hexdigest())
    return p.read_text(encoding="utf-8")

def part(s,a,b):
    return s[s.index(a):s.index(b,s.index(a))]

files=read("user/windows8/msi-files147.c")
journal=read("user/windows8/msi-journal147.c")
stream=read("kernel/windows8/stream147.inc")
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
#define STAGE ROOT W8_MAINTAIN_STAGE1410
#define FILE1 ROOT "/payload.bin"
#define CACHE ROOT "/.EngacerMSI/source.msi"
#define PRODUCT ROOT "/product.bin"
#define SUB ROOT "/Empty"
#define PAGE 4096
#define BLOCKS 2048
static unsigned char disk[BLOCKS*PAGE],io8[PAGE];
static v6_volume vol;
#define m6_volume() (&vol)
static unsigned fail_write,write_errors,clears,commits,aborts,cleanup_error,lose_stage,locked,fail_commit,close_error,limit;
static unsigned io_read(void*c,uint64_t i,void*p,unsigned n){
 if(i>=BLOCKS||n!=PAGE)abort();
 memcpy(p,disk+PAGE*i,n);return 0;
}
static unsigned io_write(void*c,uint64_t i,void*p,unsigned n){
 if(i>=BLOCKS||n!=PAGE)abort();
 if(fail_write){fail_write=0;write_errors++;return 1;}
 memcpy(disk+PAGE*i,p,n);return 0;
}
static unsigned flush(void*c){return 0;}
static void attach(void){memset(&vol,0,sizeof vol);vol.blocks=BLOCKS;vol.read=io_read;vol.write=io_write;vol.flush=flush;}
static w8_mailbox input8={.user_root="/Users/Guest",.product_root=ROOT,.source="/Users/Guest/Update.msi",.process_id=66,.command=W8_REPAIR1410},*job8=&input8;
static unsigned active_space142;
static struct {unsigned exe_context148;} owner,*spaces142[]={&owner};
"""
src+=part(proc,'static unsigned length8(','static void group_peak142')
src+=r"""
#define len8 length8
#define alloc8 malloc
#define realloc8 realloc
#define calloc8 calloc
#define free8 free
#define progress8(a,b) ((void)0)
static unsigned path_append143(char*a,const char*b,unsigned n){
 if(strlen(a)+strlen(b)>=n)return 206;
 strcat(a,b);return 0;
}
#define append8 path_append143
static v6_entry*find8(const char*s){
 for(unsigned i=0;i<V6_ENTRIES;i++)if(vol.entries[i].kind&&equal8(s,vol.entries[i].path))return vol.entries+i;
 return NULL;
}
static int stat8(const char*p,w8_file_info*i){
 v6_entry*e=find8(p);if(!e)return 1;
 *i=(w8_file_info){.kind=e->kind,.size=e->size};return 0;
}
static unsigned mkdir8(const char*p){return v6_mkdir(&vol,p);}
static unsigned mem_source(void*c,uint64_t off,void*out,unsigned n){memcpy(out,(uint8_t*)c+off,n);return 0;}
static const char*opened;
static unsigned pos;
static int open8(const char*p,unsigned mode){
 if(mode==2?!!find8(p):!find8(p))return -1;
 opened=p;pos=0;return 1;
}
static int read8(int h,void*p,unsigned n){
 unsigned out;if(v6_read(&vol,opened,pos,p,n,&out))return -1;pos+=out;return out;
}
static int write8(int h,void*p,unsigned n){return v6_put(&vol,opened,n,mem_source,p)?-1:(int)n;}
static int close8(int h){opened=NULL;return close_error;}
static unsigned load8(const char*p,void**out,unsigned cap){
 const v6_entry*e=find8(p);
 if(!e||!e->size||e->size>cap)return 0;
 *out=malloc(e->size);unsigned n;
 if(v6_read(&vol,p,0,*out,e->size,&n))abort();
 return n;
}
#define FILE_OBJECTS143 64
#define file_object_slot143(p) ((locked&&equal8(p,FILE1))?0:64)
#define installer_authority147() 0
#define archive_staging147() (abort(),1)
#define patch_source1412(p) 0
#define patch_stage_verify1412(...) (abort(),1)
#define appx_stage_verify1412(...) (abort(),1)
#define path8(p,w) (prefix8(p,STAGE))
#define user8(a,b,n,w) (memcpy((b),(const void*)(uintptr_t)(a),(n)),0)
#define string8(a,p,n) (copy8((p),(const char*)(uintptr_t)(a),n),0)
"""
src+=part(stream,'static uint32_t stream_owner147','static unsigned journal_checksum1412')
src+=stream[stream.index('static int64_t maintain_call1410'):]
src+=r"""
static int64_t sys8(unsigned call,unsigned op,uint64_t ptr,uint64_t bytes,unsigned x,unsigned y){
 if(call==W8_SYS_MAINTAIN1410){
  if(op==1&&++clears&&aborts&&cleanup_error)return -(int64_t)cleanup_error;
  if(op==2){
   commits++;
   if(lose_stage&&v6_remove_tree11(&vol,STAGE))abort();
   if(fail_commit)fail_write=1;
  }
  return maintain_call1410(op);
 }
 if(call==W8_SYS_STREAM147){
  if(op==6)aborts++;
  return stream_call147(op,ptr,bytes,x,y);
 }
 if(call==W8_SYS_INFO)return op==6?73:op==limit?0:100000000;
 if(call==W8_SYS_YIELD)return 0;
 abort();
}
typedef struct {uint8_t*data;unsigned capacity,bytes;} msij147;
typedef struct {char block[64],value[64];} msip_item147;
typedef struct {unsigned count;msip_item147 items[1];} msip_session147;
typedef struct {char *id;unsigned size,selected;uint8_t sha256[32];} msia_file147;
typedef struct {
 const char*product_root,*code,*program_alias,*product,*version,*publisher,*cabinet;
 unsigned file_count,costed,selected_files,directory_count,source_bytes;
 uint8_t source_sha256[32];msia_file147 files[1];msip_session147 properties;
} msia_plan147;
#define msip_get147(a,b) ""
static unsigned msia_file_path147(const msia_plan147*p,unsigned index,char*path){
 if(index)return 87;strcpy(path,FILE1);return 0;
}
typedef struct {void*data;} msi8_blob;
typedef struct {const char*name;unsigned size;} cab147_file;
typedef struct {unsigned count;cab147_file files[1];} cab147_archive;
static cab147_archive cab={1,{{"F1",4}}};
static const char*payload;
static msi8_blob msi8_stream(const char*s,int i){return (msi8_blob){(void*)0};}
static unsigned cab147_open(msi8_blob b,cab147_archive**a){*a=&cab;return 0;}
static void cab147_close(cab147_archive*a){}
static unsigned cab147_walk(cab147_archive*a,int(*fn)(void*,const cab147_file*,unsigned,const void*,unsigned),void*ctx){
 return fn(ctx,a->files,0,payload,2)||fn(ctx,a->files,2,payload+2,2);
}
void msij_close147(msij147*j);
unsigned msif_directories1412(const msij147*j,unsigned c);
"""
src+=part(journal,'static unsigned reserve_journal147','unsigned msij_prepare_patch1412')
src+=part(journal,'unsigned msij_write147','msij147 *msij_read147')
src+=part(files,'static unsigned stream_status147','static unsigned create_install_root1412')
src+=part(files,'unsigned msif_hash147','typedef struct {\n const cab147_file *target;')
src+=part(files,'static const win_tx_file147 *repair_record1410','unsigned msif_patch_target1412')
src+=part(files,'static unsigned update_records1410','unsigned msif_promote147')
src+=part(files,'static unsigned maintain_directories33(const msij147 *journal,unsigned create,unsigned *staged){','unsigned msif_verify147')
tests=r"""
#define CHECK(x,msg) do{if(!(x)){puts(msg);return 1;}}while(0)
static int same(const char*p,const char*value){
 char b[16];unsigned n;
 return !v6_verify(&vol,p)&&!v6_read(&vol,p,0,b,sizeof(b),&n)&&n==strlen(value)&&!memcmp(b,value,n);
}
static msia_plan147 plan={.product_root=ROOT,.code=CODE,.program_alias="C:\\Program Files\\Unique",.product="Unique",.publisher="Company",.version="1.0",.file_count=1,.costed=1,.selected_files=1,.directory_count=1,.source_bytes=4,.files={{"F1",4,1}}};
static int run(unsigned c){
 uint8_t hash[32];
 engine_sha256("pkg1",4,plan.source_sha256);
 msij147*j=msij_create147(&plan);CHECK(j,"journal");
 engine_sha256("old1",4,hash);
 CHECK(!msij_file147(j,1,"payload.bin",4,hash,WIN_TX_PAYLOAD147),"file");
 engine_sha256("",0,hash);
 CHECK(!msij_file147(j,1,"Empty",0,hash,WIN_TX_DIRECTORY1412)&&!msij_seal147(j),"folder");
 if(!c){
  attach();CHECK(!v6_format(&vol)&&!mkdir8("/Applications")&&!mkdir8("/Applications/Windows")&&!mkdir8(ROOT)&&
   !mkdir8(ROOT "/.EngacerMSI")&&!v6_put(&vol,FILE1,4,mem_source,"old1")&&!v6_put(&vol,CACHE,4,mem_source,"pkg1")&&
   !v6_put(&vol,PRODUCT,j->bytes,mem_source,j->data),"seed");
  FILE*f=fopen("seed.img","wb");if(!f||fwrite(disk,1,sizeof disk,f)!=sizeof disk)abort();fclose(f);msij_close147(j);return 0;
 }
 FILE*f=fopen("seed.img","rb");if(!f||fread(disk,1,sizeof disk,f)!=sizeof disk)abort();fclose(f);
 attach();CHECK(!v6_mount(&vol),"mount");
 if(c!=2&&c!=10&&c!=13)CHECK(!mkdir8(SUB),"fixture directory");
 unsigned damaged=c>=3&&c<=8;
 if(damaged)CHECK(!v6_put(&vol,FILE1,4,mem_source,"oops"),"corrupt");
 int update=c==9||c==10||c==11||c==12;
 job8->command=update?W8_UPDATE1410:W8_REPAIR1410;
 payload=update?"new2":c==7?"bad!":"old1";
 if(update){plan.version="2.0";engine_sha256("pkg2",4,plan.source_sha256);}
 memcpy(job8->source_sha147,plan.source_sha256,32);
 if(c==12)job8->source_sha147[0]^=1;
 lose_stage=c==4||c==13;locked=c==5||c==11;fail_commit=c==6;
 close_error=c==8;cleanup_error=c==8?5:0;
 if(c==14){CHECK(!v6_put(&vol,FILE1,4,mem_source,"oops"),"corrupt");limit=3;}
 unsigned rc=msif_maintain1410(&plan,j,update?"pkg2":"pkg1",4,0);
 attach();CHECK(!v6_mount(&vol),"remount");
 switch(c){
 case 1: CHECK(!rc&&!commits&&clears==1&&!aborts,"no-op");break;
 case 2: CHECK(!rc&&commits==1&&find8(SUB)&&find8(SUB)->kind==2,"directory only");break;
 case 3: CHECK(!rc&&commits==1&&same(FILE1,"old1"),"repair");break;
 case 4: CHECK(rc==87&&commits==1&&aborts==1&&clears==2,"missing overlay");break;
 case 5: CHECK(rc==32&&commits==1&&aborts==1&&clears==2&&!find8(STAGE),"locked rollback");break;
 case 6: CHECK(rc==1117&&commits==1&&write_errors==1&&clears==2&&aborts==1&&same(FILE1,"oops"),"failed write");break;
 case 7: CHECK(rc==23&&!commits&&aborts==1&&!find8(STAGE),"bad payload");break;
 case 8: CHECK(rc==1117&&aborts==1&&clears==1&&!commits,"preserve 1117");break;
 case 9: CHECK(!rc&&commits==1&&same(FILE1,"new2")&&same(CACHE,"pkg2"),"update");break;
 case 10: CHECK(rc==1306&&!commits&&!find8(SUB),"incomplete update");break;
 case 11: CHECK(rc==32&&commits==1&&aborts==1&&!find8(STAGE),"update rollback");break;
 case 12: CHECK(rc==87&&!commits&&!clears,"wrong update");break;
 case 13: CHECK(rc==87&&commits==1&&!find8(SUB),"missing directory stage");break;
 case 14: CHECK(rc==112&&!commits&&same(FILE1,"oops"),"space");break;
 }
 if(c!=6)CHECK(!find8(STAGE),"cleanup");
 if(c!=9)CHECK(same(CACHE,"pkg1")&&same(FILE1,(damaged&&c!=3)||c==14?"oops":"old1"),"retained contents");
 void*data;unsigned size=load8(PRODUCT,&data,WIN_TX_LIMIT147);
 CHECK(win_tx_validate147(data,size),"sealed product");
 if(c==9){
  const win_tx_header147*h=data;const win_tx_file147*r=repair_record1410(&(msij147){.data=data,.bytes=size},"payload.bin");
  engine_sha256("new2",4,hash);
  CHECK(!strcmp(h->version,"2.0")&&!memcmp(h->source_sha,plan.source_sha256,32)&&r&&!memcmp(hash,r->sha,32),"updated journal");
 }else CHECK(size==j->bytes&&!memcmp(data,j->data,size),"previous journal");
 if(c==6){
  fail_commit=0;
  CHECK(!msif_maintain1410(&plan,j,0,4,0),"retry");
  attach();CHECK(!v6_mount(&vol)&&!find8(STAGE)&&same(FILE1,"old1"),"retry persisted");
 }
 free(data);msij_close147(j);return 0;
}
int main(int argc,char**argv){
 int test=argc>1?atoi(argv[1]):0;
 if(test){if(run(test))return 1;}
 else for(unsigned i=0;i<=14;i++){
  if(run(i))return 1;
  plan.version="1.0";write_errors=commits=clears=aborts=cleanup_error=fail_commit=lose_stage=locked=close_error=limit=0;
 }
 puts("matched");return 0;
}
"""
mutations=[
 (1,"no-op","if(!status&&staged){","if(!status){"),
 (2,"directory only","if(!status&&create==2)*staged=1;",""),
 (3,"repair","unsigned staged=pending;","unsigned staged=0;"),
 (4,"missing overlay","if(published<0)status=(unsigned)-published;","if(published<0&&published!=-87)status=(unsigned)-published;"),
 (5,"locked rollback","(void)stream_status147(6,0,0);",""),
 (5,"locked rollback","int64_t cleanup=(int64_t)sys8(W8_SYS_MAINTAIN1410,1,0,0,0,0);","int64_t cleanup=0;"),
 (6,"failed write","v6_overlay_tree1410(m6_volume(),stage,input8.product_root)?-1117:0","v6_overlay_tree1410(m6_volume(),stage,input8.product_root)?0:0"),
 (7,"bad payload","if(memcmp(f->sha256,s->repair[s->current]->sha,32))return 23;",""),
 (8,"preserve 1117","if(close8(handle))status=1117;","if(close8(handle))status=23;"),
 (8,"preserve 1117","if(cleanup<0&&status!=1117)","if(cleanup<0)"),
 (9,"update","if(!status&&update)status=update_cache1410(plan,stage->journal,source,bytes);",""),
 (10,"incomplete update","update&&msif_directories1412(journal,0)?1306:0","0"),
 (11,"update rollback","if(file_object_slot143(target)<FILE_OBJECTS143)return -32;",""),
 (12,"wrong update","||memcmp(job8->source_sha147,plan->source_sha256,32)",""),
 (13,"missing directory stage","status=maintain_finish33(status,staged);","status=maintain_finish33(status,pending);"),
 (14,"space","<staged_bytes)status=112;","<staged_bytes)status=0;"),
]
with tempfile.TemporaryDirectory() as tmp:
    d=Path(tmp)
    base=["clang","-D_CRT_SECURE_NO_WARNINGS","-std=c11","-Werror","-DENGINE_M7","-DENGINE_M8","-DENGINE_M11","-DENGINE_M14","-I",str(Path("include").resolve())]
    for f in ["kernel/storage/volume6.c","runtime/sha256.c"]:
        subprocess.run(base+["-O2","-c",str(Path(f).resolve()),"-o",Path(f).stem+".obj"],cwd=d,check=True)
    for i,(case,wanted,old,new) in enumerate([(0,"matched",None,None)]+mutations):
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
print("14 cases on real V6 with remount. Controlled CAB payloads, syscall adapters, permission, capacity and fault inputs. Single failed overlay metadata write. No guest or physical disk.")
