"""Compiled scheduler and mask query. Simulated runnable threads and output pages."""
from pathlib import Path
import tempfile,subprocess
root=Path('kernel/windows8')
proc=(root/'process.c').read_text('utf8')
ops=(root/'process142.inc').read_text('utf8')
header=Path('include/engine/windows8.h').read_text('utf8')
def body(text,start):
 i=text.index(start)
 return text[i:text.index('\n}',i)+2]+'\n'
src=r'''
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define SPACES142 2
'''+proc[proc.index('typedef struct {unsigned live,generation,object,kind,access;'):proc.index('} process_object142;')+len('} process_object142;')]+'\n'
src+='\n'.join(l for l in header.splitlines() if l.startswith(('#define W8_PROCESS_TAG ','#define W8_HANDLE_TAG_MASK ')))+'\n'
src+=r'''
typedef struct {unsigned object;process_handle142 handles[32];} private_space142;
static private_space142 a,b,*spaces142[]={&a,&b};
static unsigned active_space142,space_cursor142,process_id142=100;
static process_object142 process_objects142[32];
static unsigned char ram[32];
static int user_access142(uint64_t p,unsigned n,unsigned access){return access==2&&p<=sizeof(ram)-n;}
static int user8(uint64_t p,void *v,unsigned n,unsigned op){
 if(!op||!user_access142(p,n,2))return 1;
 memcpy(ram+p,v,n);return 0;
}
static void reap_threads142(void){}
static int choose_thread142(void){return 1;}
'''
for key in ['int new_process_object142','int process_handle_slot142','unsigned worker_mask36','int choose_space142','int64_t affinity36']:
 src+=body(ops,'static '+key+'(')
trial=r'''
#define C(x,label) do{if(!(x)){puts(label);return 1;}}while(0)
int main(void){
 a.object=new_process_object142();b.object=new_process_object142();
 a.handles[0]=(process_handle142){1,2,b.object,1,0x1000};
 uint64_t h=W8_PROCESS_TAG|128;
 memset(ram,0xcc,sizeof(ram));
 C(!affinity36(UINT64_MAX,4,16,4)&&ram[4]==1&&ram[16]==1&&ram[8]==0xcc&&ram[20]==0xcc,"self");
 process_objects142[b.object].affinity36=0;
 C(!affinity36(h,4,16,8)&&ram[4]==0&&ram[11]==0&&ram[16]==1&&ram[23]==0,"child");
 space_cursor142=1;
 C(choose_space142()&&active_space142==0,"skip");
 process_objects142[b.object].affinity36=WINDOWS_ONLINE36;
 C(choose_space142()&&active_space142==1,"resume");
 active_space142=0;
 C(affinity36(h+64,4,16,8)==-6,"stale");
 a.handles[0].access=0;
 C(affinity36(h,4,16,8)==-5,"rights");
 a.handles[0].access=0x400;a.handles[0].kind=2;
 C(affinity36(h,4,16,8)==-6,"thread");
 ram[4]=0xcc;
 C(affinity36(UINT64_MAX,4,30,8)==-998&&ram[4]==0xcc,"preflight");
 puts("matched");return 0;
}
'''
changes=[
 ('child','allowed=worker_mask36(object)','allowed=WINDOWS_ONLINE36'),
 ('skip','!(worker_mask36(spaces142[slot]->object)&(1u<<WINDOWS_WORKER36))','0'),
 ('rights','if(!(space->handles[h].access&0x1400u))','if(0)'),
 ('thread','||space->handles[h].kind!=1',''),
 ('preflight','||!user_access142(system,width,2)',''),
 ('self','affinity36=WINDOWS_ONLINE36','affinity36=0')]
with tempfile.TemporaryDirectory() as tmp:
 for i,(wanted,a,b) in enumerate([('matched',None,None)]+changes):
  if a and src.count(a)!=1:raise ValueError(a)
  (Path(tmp)/'host.c').write_text((src.replace(a,b) if a else src)+trial)
  exe=Path(tmp)/'trial.exe'
  subprocess.run(['clang','-O2','host.c','-o',exe],cwd=tmp,check=True)
  r=subprocess.run([exe],capture_output=True,text=True)
  if (r.returncode,r.stdout.strip())!=(int(bool(i)),wanted):raise RuntimeError(i,r)
  print(i,'detected' if i else 'original',wanted)

