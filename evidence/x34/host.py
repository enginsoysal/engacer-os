"""X34. Run python host.py from the source checkout with Clang.
Compiled InstallFinalize branch, interrupted completion, file verification,
journal I/O, kernel staging and V6 volume. Synthetic plan, empty registry,
RAM disk, controlled syscall adapters and write faults. No guest execution.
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
transaction=read("kernel/windows8/transaction147.inc")
install=read("user/windows8/msi-install147.c")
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
#define PENDING ROOT "/.EngacerMSI/transaction.bin"
#define READY ROOT WIN_TX_READY1412
#include <setjmp.h>
static jmp_buf cut;
#define FILE1 ROOT "/payload.bin"
#define CACHE ROOT "/.EngacerMSI/source.msi"
#define PRODUCT ROOT "/product.bin"
#define SUB ROOT "/Empty"
#define PAGE 4096
#define BLOCKS 2048
static unsigned char disk[BLOCKS*PAGE],io8[PAGE];
static v6_volume vol;
#define m6_volume() (&vol)
static unsigned fail_write,write_errors,locked,close_error,cut_after,writes,phase,mutation,ready_signals,moves,verify_error,cut_phase,authority;
static unsigned io_read(void*c,uint64_t i,void*p,unsigned n){
 if(i>=BLOCKS||n!=PAGE)abort();
 memcpy(p,disk+PAGE*i,n);return 0;
}
static unsigned io_write(void*c,uint64_t i,void*p,unsigned n){
 if(i>=BLOCKS||n!=PAGE)abort();
 if(fail_write){fail_write=0;write_errors++;return 1;}
 memcpy(disk+PAGE*i,p,n);
 if(phase==cut_phase&&++writes==cut_after)longjmp(cut,1);
 return 0;
}
static unsigned flush(void*c){return 0;}
static void attach(void){memset(&vol,0,sizeof vol);vol.blocks=BLOCKS;vol.read=io_read;vol.write=io_write;vol.flush=flush;}
static w8_mailbox input8={.user_root="/Users/Guest",.product_root=ROOT,.source="/Users/Guest/Update.msi",.process_id=66,.command=W8_INSTALL},*job8=&input8;
static unsigned active_space142;
static struct {uint64_t app_generation1410;} owner={73},*spaces142[]={&owner};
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
#define file_object_slot143(p) ((locked&&equal8(p,PRODUCT))?0:64)
#define installer_authority147() authority
static void metadata_path143(const char*path,char*out){strcpy(out,"/NoAttachedMetadata");}
static unsigned exact8(const char*s,unsigned off,void*out,unsigned size){
 unsigned count;return v6_read(&vol,s,off,out,size,&count)||count!=size;
}
static void capture_text(const char*s){if(!strcmp(s,"MSI_COMMIT_READY pid="))ready_signals++;}
#define serial_text capture_text
#define serial_hex(a) ((void)0)
"""
src+=part(grants,'static unsigned bundle_control_path1410','static unsigned bundle_installer_path1412')
src+=part(transaction,'static unsigned transaction_pending147','static int64_t alias_set147')
src+=transaction[transaction.index('static unsigned installer_user_grant147'):]
src+=r"""
static void change_ready(unsigned mode){
 void*data;unsigned n=load8(READY,&data,WIN_TX_LIMIT147);
 if(!n)abort();
 win_tx_header147*h=data;
 if(mode==1)h->checksum[0]^=1;
 else{
  if(mode==2)h->version[0]='2';
  if(mode==3)h->install_generation++;
  if(mode==4)strcpy(h->user,"/Users/Other");
  if(mode==5)h->install_generation=0;
  if(mode==6){n=sizeof(*h);h->bytes=n;h->records=h->files=0;}
  if(!win_tx_digest147(data,n,h->checksum)||!win_tx_validate147(data,n))abort();
 }
 if(v6_put(&vol,READY,n,mem_source,data))abort();
 free(data);
}
static int64_t sys8(unsigned call,uint64_t op,uint64_t ptr,uint64_t bytes,unsigned x,unsigned y){
 if(call==W8_SYS_MOVE){
  const char*s=(void*)(uintptr_t)op,*t=(void*)(uintptr_t)ptr;
  if(bytes!=2||x||y)abort();
  phase=equal8(t,READY)?1:2;moves++;
  if(mutation==7&&phase==1)fail_write=1;
  if(mutation==8&&phase==2)fail_write=1;
  int64_t rc=staging_move147(s,t);
  if(!rc&&phase==1&&mutation&&mutation<=6)change_ready(mutation);
  if(!rc&&phase==1&&mutation==9)longjmp(cut,1);
  phase=0;
  return rc;
 }
 if(call==W8_SYS_INFO&&op==W8_INFO_INSTALL_GENERATION1412)return owner.app_generation1410;
 if(call==W8_SYS_PROCESSES148)return -1;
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
void msij_close147(msij147*j);
#define print8(a) ((void)0)
#define number8(a) ((void)0)
#define msireg_verify1412(j) verify_error
"""
src+=part(journal,'static unsigned reserve_journal147','unsigned msij_prepare_patch1412')
src+=part(journal,'unsigned msij_write147','unsigned msij_restore147')
src+=part(files,'static unsigned make_path147','static unsigned stage_path147')
src+=part(files,'unsigned msif_directory147','static unsigned create_install_root1412')
src+=part(files,'unsigned msif_hash147','typedef struct {msia_plan147*plan;')
src+=files[files.index('static unsigned maintain_directories33(const msij147 *journal,unsigned create,unsigned *staged){'):]
src+=part(install,'static unsigned verify_installation1412','static unsigned install_folders1412')
src+=part(install,'static unsigned publish_install34','unsigned msia_install147')
src+=install[install.index('unsigned msia_finalize_interrupted1412(void)'):]
src+=r"""
static unsigned install_end(msij147*j,unsigned files,unsigned required_effects,unsigned applied_effects){
 unsigned status=0,final=0,shortcuts=0;
 const char*pending=PENDING,*ready=READY,*product=PRODUCT;
 do{
"""
src+=part(install,'   const win_tx_header147*h=(const void*)j->data;if(!files','\n  }\n  sys8(W8_SYS_YIELD')
src+=r"""
 }while(0);
 return !status&&!final?50:status;
}
"""
tests=r"""
#define CHECK(x,msg) do{if(!(x)){puts(msg);return 1;}}while(0)
static msia_plan147 plan={.product_root=ROOT,.code=CODE,.program_alias="C:\\Program Files\\Unique",.product="Unique",.publisher="Company",.version="1.0",.costed=1,.source_bytes=4};
static int same_record(const char*path,msij147*j){
 void*data;unsigned n=load8(path,&data,WIN_TX_LIMIT147);
 if(!n)return 0;
 int ok=n==j->bytes&&!memcmp(data,j->data,n)&&win_tx_validate147(data,n);
 free(data);return ok;
}
static int reboot(void){attach();phase=0;return v6_mount(&vol);}
static int run(unsigned c){
 uint8_t hash[32];
 fail_write=write_errors=locked=close_error=cut_after=writes=phase=mutation=ready_signals=moves=verify_error=cut_phase=0;
 authority=1;owner.app_generation1410=73;input8.command=W8_INSTALL;
 engine_sha256("pkg1",4,plan.source_sha256);
 msij147*j=msij_create147(&plan);CHECK(j,"journal");
 engine_sha256("old1",4,hash);
 CHECK(!msij_file147(j,1,"payload.bin",4,hash,WIN_TX_PAYLOAD147),"file");
 CHECK(!msij_file147(j,1,".EngacerMSI/source.msi",4,plan.source_sha256,WIN_TX_CACHE147)&&!msij_seal147(j),"cache");
 if(!c){
  attach();CHECK(!v6_format(&vol)&&!mkdir8("/Applications")&&!mkdir8("/Applications/Windows")&&!mkdir8(ROOT)&&
   !mkdir8(ROOT "/.EngacerMSI")&&!v6_put(&vol,FILE1,4,mem_source,"old1")&&!v6_put(&vol,CACHE,4,mem_source,"pkg1")&&
   !msij_write147(j,PENDING),"seed");
  FILE*f=fopen("seed.img","wb");if(!f||fwrite(disk,1,sizeof disk,f)!=sizeof disk)abort();fclose(f);msij_close147(j);return 0;
 }
 FILE*f=fopen("seed.img","rb");if(!f||fread(disk,1,sizeof disk,f)!=sizeof disk)abort();fclose(f);
 CHECK(!reboot()&&transaction_pending147()&&transaction_keep147()==2&&same_record(PENDING,j),"pending");
 if(c==2)CHECK(!v6_put(&vol,FILE1,4,mem_source,"oops"),"corrupt");
 if(c==3)verify_error=23;
 if(c==4)locked=1;
 if(c==5)authority=0;
 if(c==6)close_error=1;
 if(c>=7&&c<=14)mutation=c-6;
 if(c>=15&&c<=20)mutation=9;
 if(c>=21&&c<=26){cut_phase=c<=23?1:2;cut_after=(unsigned[]){1,419,841}[(c-21)%3];}
 if(c==27)CHECK(!v6_put(&vol,CACHE,4,mem_source,"oops"),"corrupt");
 if(setjmp(cut)){
  CHECK(!reboot(),"reboot");
  if(c==21||c==22){
   CHECK(!ready_signals&&same_record(PENDING,j)&&!find8(PRODUCT)&&!find8(READY)&&msia_finalize_interrupted1412()==2,"precommit cut");
  }else if(c==26){
   CHECK(ready_signals==1&&same_record(PRODUCT,j)&&!find8(READY)&&!find8(PENDING),"postcommit cut");
  }else{
   CHECK(ready_signals==(c==23?0:1)&&same_record(READY,j)&&transaction_keep147()==2&&!find8(PRODUCT)&&!find8(PENDING),"ready cut");
   input8.command=W8_REMOVE;
   if(c==16)CHECK(!v6_put(&vol,FILE1,4,mem_source,"oops"),"corrupt");
   if(c==17)change_ready(1);
   if(c==18)owner.app_generation1410++;
   if(c==19)change_ready(5);
   if(c==20)CHECK(!v6_put(&vol,PENDING,j->bytes,mem_source,j->data),"second journal");
   unsigned rc=msia_finalize_interrupted1412();
   CHECK(!reboot(),"remount");
   if(c==16)CHECK(rc==23&&find8(READY)&&!find8(PRODUCT),"recovery verification");
   else if(c==17)CHECK(rc==13&&transaction_keep147()==3&&!find8(PRODUCT),"recovery corruption");
   else if(c==18)CHECK(rc==13&&transaction_keep147()==3&&!find8(PRODUCT),"recovery generation");
   else if(c==19)CHECK(rc==13&&!find8(PRODUCT),"zero generation");
   else if(c==20)CHECK(rc==13&&!find8(PRODUCT)&&find8(PENDING)&&find8(READY),"dual journal");
   else CHECK(!rc&&same_record(PRODUCT,j)&&!transaction_pending147()&&msia_finalize_interrupted1412()==2,"resume once");
  }
  msij_close147(j);return 0;
 }
 unsigned rc=install_end(j,c!=28,1,c!=29);
 CHECK(!reboot(),"remount");
 switch(c){
 case 1: CHECK(!rc&&moves==2&&ready_signals==1&&same_record(PRODUCT,j)&&!transaction_pending147(),"published");break;
 case 2: CHECK(rc==23&&!moves,"verify payload");break;
 case 3: CHECK(rc==23&&!moves,"verify effects");break;
 case 4: CHECK(rc==32&&moves==2&&same_record(READY,j),"locked");break;
 case 5: CHECK(rc==5&&moves==1&&!ready_signals,"authority");break;
 case 6: CHECK(rc==1117&&!moves,"file IO");break;
 case 7: CHECK(rc==1117&&moves==1&&transaction_keep147()==3,"bad checksum");break;
 case 8: CHECK(rc==1117&&moves==1&&transaction_keep147()==2,"changed record");break;
 case 9: CHECK(rc==1117&&moves==1&&transaction_keep147()==3&&!msij_read147(READY,ROOT,input8.user_root),"stale generation");break;
 case 10: CHECK(rc==1117&&moves==1&&transaction_keep147()==3&&!msij_read147(READY,ROOT,input8.user_root),"foreign owner");break;
 case 11: CHECK(rc==1117&&moves==1&&find8(READY),"generation changed");break;
 case 12: CHECK(rc==1117&&moves==1&&find8(READY),"short record");break;
 case 13: CHECK(rc==1117&&moves==1&&write_errors==1&&!ready_signals&&same_record(PENDING,j),"first write failure");break;
 case 14: CHECK(rc==1117&&moves==2&&write_errors==1&&ready_signals==1&&same_record(READY,j),"second write failure");break;
 case 27: CHECK(rc==23&&!moves,"verify cache");break;
 case 28: CHECK(rc==50&&!moves,"missing promotion");break;
 case 29: CHECK(rc==50&&!moves,"missing effects");break;
 default: CHECK(0,"missed cut");
 }
 if(c!=1)CHECK(!find8(PRODUCT)&&transaction_pending147(),"no publication");
 msij_close147(j);return 0;
}
int main(int argc,char**argv){
 int test=argc>1?atoi(argv[1]):0;
 if(test){if(run(test))return 1;}
 else for(unsigned i=0;i<=29;i++)if(run(i))return 1;
 puts("matched");return 0;
}
"""
mutations=[
 (1,"published",'serial_text("MSI_COMMIT_READY pid=");',''),
 (2,"verify payload","status=verify_installation1412(j);","status=0;"),
 (3,"verify effects","if(!status)status=msireg_verify1412(journal);",""),
 (4,"locked","if(check)return check;",""),
 (5,"authority","if(!installer_authority147())return -5;",""),
 (6,"file IO","if(close8(handle))status=1117;","if(close8(handle))status=23;"),
 (7,"bad checksum","if(!saved)return 1117;","if(!saved)return 0;"),
 (8,"changed record","if(changed)return 1117;",""),
 (9,"stale generation","!win_tx_generation147(data,sys8(W8_SYS_INFO,W8_INFO_INSTALL_GENERATION1412,0,0,0,0))","0"),
 (10,"foreign owner","!win_tx_bound147(data,root,user,0)","0"),
 (13,"first write failure","if(v6_rename(m6_volume(),source,target,0))return -1117;","if(v6_rename(m6_volume(),source,target,0))return -23;"),
 (14,"second write failure","return result<0?(unsigned)-result:0;","return 0;"),
 (15,"resume once","return status==2?13:status;","return 13;"),
 (16,"recovery verification","header->install_generation?verify_installation1412(journal):13","header->install_generation?0:13"),
 (17,"recovery corruption","if(!journal)return 13;","if(!journal)return 0;"),
 (18,"recovery generation","!win_tx_generation147(&header,spaces142[active_space142]->app_generation1410)","0"),
 (19,"zero generation","header->install_generation?verify_installation1412(journal):13","verify_installation1412(journal)"),
 (20,"dual journal","if(!stat8(product,&info)||!stat8(pending,&info))","if(!stat8(product,&info))"),
 (28,"missing promotion","if(!files||(required_effects&~applied_effects)","if((required_effects&~applied_effects)"),
 (29,"missing effects","if(!files||(required_effects&~applied_effects)","if(!files"),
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
print("29 cases on real V6 with remount. RAM disk, cuts after writes 1, 419 and 841 of each rename and immediately after readiness. Includes failed writes, retained journals, verified recovery. No guest or physical disk.")
