"""Run from X31 source root with Python, clang and lld-link.
Actual installer review, PE recognition and standalone setup capture, with
two synthetic PE inputs. Launch is observed at the kernel dispatcher boundary.
Memory-only storage. Does not execute either image or replace a QEMU run.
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
pe=read(k/'pe32_1410.inc')
review=read('user/windows8/exe148.c')
for f in ['wintxn147.h','winproduct147.h','winpe32_1410.h','windows8.h','winexe148.h']:
    read('include/engine/'+f)
read('runtime/sha256.c')
src=r"""
#define ENGINE_M14
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <engine/windows8.h>
#include <engine/wintxn147.h>
#include <engine/winexe148.h>
#define length8 strlen
#define copy8(a,b,c) snprintf((a),(c),"%s",(b))
#define V6_ENTRIES 24
enum {V6_OK=0,V6_INVALID=1,V6_NOTFOUND=2,V6_BUSY=3,V6_EXISTS=4};
typedef struct {char path[256];unsigned kind,size;uint8_t bytes[65536];} v6_entry;
typedef struct {v6_entry entries[V6_ENTRIES];} v6_volume;
static v6_volume vol;
#define m6_volume() (&vol)
static v6_entry *find8(const char*s){
 for(int i=0;i<V6_ENTRIES;i++)if(vol.entries[i].kind&&!strcmp(s,vol.entries[i].path))return vol.entries+i;
 return NULL;
}
static v6_entry *create(const char*s,unsigned kind){
 if(strlen(s)>255||find8(s))abort();
 for(int i=0;i<V6_ENTRIES;i++)if(!vol.entries[i].kind){
  v6_entry *e=vol.entries+i;strcpy(e->path,s);e->kind=kind;e->size=0;return e;
 }
 abort();
}
static unsigned exact8(const char*s,uint64_t off,void*out,unsigned n){
 v6_entry*e=find8(s);
 if(!e||off+n>e->size)return 1;
 memcpy(out,e->bytes+off,n);return 0;
}
static int path_append143(char*a,const char*b,unsigned n){
 if(strlen(a)+strlen(b)>=n)return 1;
 strcat(a,b);return 0;
}
static unsigned hash_file8(const char*s,unsigned bytes,uint8_t*out){
 v6_entry*e=find8(s);if(!e||e->size!=bytes)return 1;engine_sha256(e->bytes,e->size,out);return 0;
}
static int v6_verify(v6_volume*v,const char*s){return !find8(s);}
static unsigned v6_put(v6_volume*v,const char*s,unsigned bytes,unsigned(*fn)(void*,uint64_t,void*,unsigned),void*ctx){
 v6_entry*e=create(s,1);if(bytes>sizeof(e->bytes))abort();
 e->size=bytes;return fn(ctx,0,e->bytes,bytes);
}
"""
for marker in ['static int prefix8(', 'static unsigned memory_source8(']:
    src+=part(proc,marker,'\n')+'\n'
src+=r"""
static int v6_remove_tree11(v6_volume*v,const char*s){
 if(!find8(s))return V6_NOTFOUND;
 for(unsigned i=0;i<V6_ENTRIES;i++)if(v->entries[i].kind&&prefix8(v->entries[i].path,s))v->entries[i].kind=0;
 return 0;
}
static int v6_remove(v6_volume*v,const char*s){
 if(!find8(s)||find8(s)->kind!=1)return V6_INVALID;
 find8(s)->kind=0;return 0;
}
static int v6_rename(v6_volume*v,const char*a,const char*b,int flags){
 if(!find8(a)||find8(b))return V6_INVALID;
 strcpy(find8(a)->path,b);return 0;
}
static int v6_replace_tree1412(v6_volume*v,const char*a,const char*b){
 if(!find8(a)||find8(b))return V6_INVALID;
 for(unsigned i=0;i<V6_ENTRIES;i++){
  v6_entry*e=v->entries+i;
  if(e->kind&&prefix8(e->path,a)){
   char tmp[256];strcpy(tmp,b);strcat(tmp,e->path+strlen(a));strcpy(e->path,tmp);
  }
 }
 return 0;
}
static unsigned protected_prepare143(const char*s){
 char root[256];strcpy(root,s);*strrchr(root,'/')=0;create(root,2);create(s,2);return 0;
}
static unsigned app_generation1410(const char*s,unsigned x,uint64_t*out){*out=891;return 0;}
static int stale;
unsigned w8_capture_install_target1412(unsigned cmd,const char*r,const char*u,w8_install_target1412*t){
 strcpy(t->root,r);strcpy(t->user,u);t->generation=891+stale;return 0;
}
#define w8_install_target_current1412(c,r,u,t) (find8(r)!=NULL)
static w8_mailbox input8,job,*job8=&job;
typedef struct {char setup_id1412[33],named_owner1410[65];unsigned setup_published1412,image_pin148;} private_space142;
static private_space142 space,*spaces142[]={&space};
static unsigned active_space142,launches,last_x86,mailbox_calls;
static struct {unsigned status;} info,*root_info142=&info;
unsigned w8_pending(void){return 0;}
void w8_cancel(void){abort();}
static int user8(uint64_t a,void*p,unsigned n,int mode){mailbox_calls++;return 0;}
static unsigned launch142(unsigned cmd,const char*s,const char*r,const char*u,const char*args,unsigned component,const char*alias,unsigned x86){
 if(cmd!=W8_RUN||alias||component||*args||!find8(s)||!find8(r))abort();
 launches++;last_x86=x86;strcpy(input8.product_root,r);memset(space.named_owner1410,'b',64);return 0;
}
static v6_entry *current;
static unsigned pos;
static int stat8(const char*s,w8_file_info*fi){
 v6_entry*e=find8(s);if(!e)return 1;
 *fi=(w8_file_info){.kind=e->kind,.size=e->size,.identity=(unsigned)(e-vol.entries)+1};return 0;
}
static int open8(const char*s,int flags){current=find8(s);pos=0;return current?1:-1;}
static int read8(int f,void*p,unsigned n){if(exact8(current->path,pos,p,n))return -1;pos+=n;return n;}
static unsigned seek8(int f,unsigned offset,int mode){return pos=offset;}
static int close8(int f){return 0;}
static void fail8(const char*s){fprintf(stderr,"%s",s);abort();}
static void progress8(int n,const char*s){}
"""
src+=part(review,'static unsigned executable_machine148','void exe148_execute')
src+=part(pe,'#include','static unsigned pe32_copy1410')
src+=part(proc,'static unsigned setup_scope_active1412(void){','#endif')
src+=part(ops,'typedef struct {\n uint64_t magic,generation,drive_bytes;', 'static unsigned published_setup_path1412')
src+=part(ops,'static unsigned setup_source_read1412','#endif')
src+=part(ops,'static unsigned child_image142','static unsigned environment_validate143')
src+=part(ops,'static unsigned setup_image31','/* Only the desktop can consume')
tests=r"""
#define CHECK(x,msg) do{if(!(x)){puts(msg);return 1;}}while(0)
static unsigned start(const char*s,const uint8_t*d){
 return w8_start_standalone_setup1412(s,d,"/Users/Guest","New Tool");
}
int main(void){
 const char*names[]={"/Users/Guest/Downloads/A 8.exe","/Users/Guest/Documents/Second.exe"};
 uint8_t digest[2][32];
 for(unsigned i=0;i<2;i++){
  v6_entry*e=create(names[i],1);FILE*f=fopen(i?"x64.exe":"x86.exe","rb");if(!f)abort();
  e->size=fread(e->bytes,1,sizeof(e->bytes),f);fclose(f);
  engine_sha256(e->bytes,e->size,digest[i]);
  strcpy(job.source,names[i]);exe148_review();
  CHECK(job.profile147==W8_PROFILE_SETUP1412&&!strcmp(job.product,i?"Windows x64 EXE":"Windows x86 EXE")&&!memcmp(digest[i],job.source_sha147,32),"review");
 }
 v6_entry*e=find8(names[0]);
 unsigned pe;memcpy(&pe,e->bytes+60,4);
 unsigned arch;
 uint8_t save=e->bytes[pe+6];e->bytes[pe+6]=0;
 CHECK(child_image142(names[0])==216&&setup_image31(names[0],&arch)==193,"malformed PE32");
 e->bytes[pe+6]=save;
 e->bytes[e->size-1]^=1;
 CHECK(start(names[0],digest[0])==V6_INVALID&&launches==0,"modified source");
 e->bytes[e->size-1]^=1;
 char root[256],other[256],published[256],stage[256],file[256],drive[256];
 standalone_setup_root1412("/Users/Guest",digest[0],root);
 standalone_setup_root1412("/Users/Other",digest[0],other);
 CHECK(strcmp(root,other),"profile binding");
 standalone_setup_root1412("/Users/Guest",digest[1],other);
 CHECK(strcmp(root,other),"source binding");
 stale=1;
 CHECK(start(names[0],digest[0])==V6_INVALID&&!launches&&!find8(root),"stale generation");
 stale=0;
 for(unsigned j=0;j<5;j++){
  int x86=j!=3;
  const char*s=names[!x86];uint8_t*d=digest[!x86];
  CHECK(!start(s,d)&&last_x86==x86&&launches==j+1,"architecture");
  CHECK(mailbox_calls==(j>=3?2:0),"mailbox");
  CHECK(setup_scope_active1412()&&space.image_pin148==1+!x86&&
   !strcmp(input8.startup_directory,x86?root:other)&&!strcmp(setup_capture1412.standalone,input8.startup_directory),"private root and pin");
  strcpy(stage,setup_capture1412.stage);
  CHECK(prefix8(stage,input8.startup_directory)&&strstr(stage,"/.Engacer/Setup/")&&!strcmp(stage+strlen(stage)-8,".pending"),"pending stage");
  char key[33];space.named_owner1410[0]='c';setup_key1412(key,space.named_owner1410,d);
  CHECK(strcmp(key,space.setup_id1412),"owner binding");
  strcpy(published,stage);published[strlen(stage)-8]=0;
  create(stage,2);
  strcpy(drive,stage);strcat(drive,"/Drive");create(drive,2);
  strcpy(file,drive);strcat(file,"/fresh.exe");
  v6_entry*child=find8(names[1]);CHECK(child_image142(names[1])==0,"x64 child recognition");
  v6_put(&vol,file,child->size,memory_source8,child->bytes);
  info.status=j==0?1602:0;setup_capture1412.child_status=j==1?23:0;
  if(j==2)e->bytes[e->size-1]^=1;
  unsigned rc=finish_setup_capture1412();
  if(j==2)e->bytes[e->size-1]^=1;
  CHECK(!find8(stage)&&!setup_capture1412.stage[0],"stage cleanup");
  if(j<3){
   CHECK(!find8(root)&&!find8(published)&&(!j||rc!=0),j==0?"cancel cleanup":j==1?"child failure":"source recheck");
  }else{
   strcpy(file,published);strcat(file,"/Drive/fresh.exe");
   uint8_t got[32];
   CHECK(!rc&&find8(file)&&!hash_file8(file,child->size,got)&&!memcmp(got,digest[1],32),"published payload");
   strcpy(file,input8.startup_directory);strcat(file,"/product.bin");
   CHECK(find8(file)&&start(s,d)==V6_EXISTS&&launches==j+1,"existing product");
  }
 }
 w8_install_target1412 ticket;
 w8_capture_install_target1412(W8_INSTALL,root,"/Users/Guest",&ticket);
 CHECK(!start_setup1412(names[1],digest[1],digest[1],&ticket,0),"associated install");
 strcpy(stage,setup_capture1412.stage);
 create(stage,2);
 info.status=1602;
 CHECK(!finish_setup_capture1412()&&!find8(stage)&&find8(published)&&find8(root),"stage cleanup");
 puts("matched");return 0;
}
"""
mutations=[
 ("review","job8->profile147=W8_PROFILE_SETUP1412;","job8->profile147=0;"),
 ("malformed PE32","pe32_parse_file1410(source,&image)?0:193","0"),
 ("modified source","setup_image31(source,&i386)||hash_file8(source,image->size,actual)||memcmp(actual,digest,32)","setup_image31(source,&i386)"),
 ("profile binding","engine_sha256_update(&hash,user,length8(user)+1);",""),
 ("source binding","engine_sha256_update(&hash,digest,32);\n engine_sha256_final(&hash,actual);","engine_sha256_final(&hash,actual);"),
 ("stale generation","header.install_generation!=ticket->generation","0"),
 ("architecture",'arguments&&i386?header.alias:0,arguments&&i386?2u:i386','arguments&&i386?header.alias:0,0'),
 ("mailbox","if(i386)return V6_OK;",""),
 ("private root and pin","->image_pin148=(unsigned)(image-m6_volume()->entries)+1","->image_pin148=0"),
 ("pending stage",'copy8(root+length,".pending",256-length);',''),
 ("owner binding","engine_sha256_update(&hash,owner,64);",""),
 ("cancel cleanup","!status&&!root_info142->status&&find8(drive)","!status&&find8(drive)"),
 ("child failure","root_info142->status?V6_OK:setup_capture1412.child_status","0"),
 ("source recheck","memcmp(digest,receipt->source_digest,sizeof(digest))","0"),
 ("stage cleanup","if(find8(stage)){","if(0){"),
 ("published payload","if(!status&&receipt->drive_files){","if(0){"),
 ("existing product","else status=v6_rename(m6_volume(),marker,product,0);","else status=0;"),
]
with tempfile.TemporaryDirectory() as tmp:
    d=Path(tmp)
    (d/'fixture.c').write_text("int g=11; int *volatile p=&g; void start(void){*p=6;}")
    for arch,target in [('x86','i686'),('x64','x86_64')]:
        subprocess.run(["clang","-target",target+"-pc-windows-msvc","-c","fixture.c","-o",arch+".obj"],cwd=d,check=True)
        subprocess.run(["lld-link","/entry:start","/subsystem:console","/nodefaultlib","/timestamp:0","/out:"+arch+".exe",arch+".obj"],cwd=d,check=True)
        print(arch,hashlib.sha256((d/(arch+'.exe')).read_bytes()).hexdigest())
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
print("Compiled review, PE recognition, private setup admission, receipt creation, cancellation and staged publication. In-memory volume, controlled dispatcher, generation and mailbox. No guest execution or disk persistence tested here.")
