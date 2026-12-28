"""Exercise production resize and inherited positions with simulated dirty pages."""
from pathlib import Path
import tempfile,subprocess
root=Path('kernel/windows8')
proc=(root/'process.c').read_text('utf8')
files=(root/'files143.inc').read_text('utf8')
def body(text,start):
 i=text.index(start)
 return text[i:text.index('\n}',i)+2]+'\n'
src=r'''
#include <stdint.h>
#include <stdio.h>
#include <string.h>
static uint64_t file_capacity36(void){return 1ULL<<30;}
#define SPACES142 2
typedef struct {unsigned access,object,shared,live,generation;uint64_t position;} file8;
typedef struct {file8 files[32];} space;
static space parent,child,*spaces142[]={&parent,&child};
typedef struct {unsigned count;struct {unsigned index;uint64_t page;} entries[3];uint64_t next;} file_dirty_chunk143;
typedef struct {uint64_t size,backing_size,chunks;unsigned dirty;} file_object143;
static file_object143 file,*file_objects143[]={&file};
static unsigned fail,changed,freed,file_dirty_pages143=2;
static unsigned char tail[4096];
static uint64_t file_dirty143(file_object143 *o,unsigned index,unsigned keep){
 return fail||o!=&file||index!=1||!keep?0:(uintptr_t)tail;
}
static void file_free_page143(uint64_t page){if(page==17)++freed;}
static void file_modified143(file_object143 *o){if(o==&file)++changed;}
'''+body(files,'static unsigned file_resize143(')+body(files,'static uint64_t *file_position143(')+body(proc,'static unsigned file_end36(')
trial=r'''
#define C(x,label) do{if(!(x)){puts(label);return 1;}}while(0)
int main(void){
 file_dirty_chunk143 chunk={2,{{1,13},{2,17}}};
 memset(tail,0x55,sizeof(tail));
 file.size=file.backing_size=9000;file.chunks=(uintptr_t)&chunk;
 file8 *p=&parent.files[0],*g=&child.files[2];
 *p=(file8){2,0,1,1,47,4101};
 *g=(file8){1,0,1,1,47,0};
 C(file_end36(g)==5&&!changed&&file.size==9000,"read only");
 g->access=2;fail=1;
 C(file_end36(g)==8&&!file.dirty&&file.size==9000&&!changed,"allocation failure");
 fail=0;
 C(!file_end36(g)&&file.size==4101&&file.backing_size==4101&&changed==1&&file.dirty,"shrink");
 C(freed==1&&file_dirty_pages143==1&&chunk.entries[0].page==13&&!chunk.entries[1].page,"reclaim");
 for(unsigned i=0;i<4096;i++)C(tail[i]==(i<5?0x55:0),"tail");
 p->position=9900;
 C(!file_end36(g)&&file.size==9900&&file.backing_size==4101&&p->position==9900,"extend");
 p->position=67108865;
 C(!file_end36(g)&&file.size==67108865&&changed==3,"large");
 p->position=(1ULL<<30)+1;
 C(file_end36(g)==223&&file.size==67108865&&changed==3,"limit");
 puts("matched");return 0;
}
'''
changes=[
 ('read only','if(!(grant->access&2))','if(0)'),
 ('allocation failure','*file_position143(grant)','grant->position'),
 ('allocation failure','if(!page)return 8;','if(!page)return 0;'),
 ('shrink','object->backing_size=size','object->backing_size=0'),
 ('reclaim','--file_dirty_pages143','++file_dirty_pages143'),
 ('tail','memset((void*)(uintptr_t)(page+(size&4095)),0,','memset((void*)(uintptr_t)(page+(size&4095)),1,'),
 ('large','size>file_capacity36()','size>64*1024*1024'),
 ('limit','return 223;','return 0;')]
with tempfile.TemporaryDirectory() as tmp:
 for i,(wanted,a,b) in enumerate([('matched',None,None)]+changes):
  if a and src.count(a)!=1:raise ValueError(a)
  (Path(tmp)/'host.c').write_text((src.replace(a,b) if a else src)+trial)
  exe=Path(tmp)/'trial.exe'
  subprocess.run(['clang','-O2','host.c','-o',exe],cwd=tmp,check=True)
  r=subprocess.run([exe],capture_output=True,text=True)
  if (r.returncode,r.stdout.strip())!=(int(bool(i)),wanted):raise RuntimeError(i,r)
  print(i,'detected' if i else 'original',wanted)

