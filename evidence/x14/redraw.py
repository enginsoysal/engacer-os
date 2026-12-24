"""Exercise the real LVM_REDRAWITEMS dispatch with an instrumented paint sink."""
from pathlib import Path
import tempfile,subprocess
src=Path('user/windows8/listview144.inc').read_text()
a=src.index(' if(msg==0x1015)')
b=src.index(' if(msg==0x102f)',a)
dispatch=src[a:b]
main=r'''
#include <stdint.h>
typedef struct {int left,top,right,bottom;} win_rect144;
typedef struct {int handle,columns,top;unsigned count;} state;
static int queued,enabled;
static int f_GetClientRect(int h,win_rect144 *r){r->bottom=110;return h==9;}
static int f_InvalidateRect(int h,void *rect,int erase){
 if(h!=9||!enabled)return 0;
 ++queued;
 return 1;
}
static void last8(int e){}
static int command(unsigned msg,uint64_t wp,int64_t lp){
 state v={9,1,3,20},*c=&v,*w=&v,*m=&v;
 DISPATCH
 return -1;
}
int main(void){
 enabled=1;
 if(command(0x1015,5,7)!=1||queued!=1)return 1;
 if(command(0x1015,0,2)!=1||command(0x1015,11,14)!=1||queued!=1)return 2;
 if(command(0x1015,4,3)||command(0x1015,20,20)||command(0x1015,0,-1)||queued!=1)return 3;
 enabled=0;
 if(command(0x1015,3,3))return 4;
 return 0;
}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'redraw.c'
 for label,old,new,code in [('original','','',0),('fake repaint','return f_InvalidateRect(w->handle,0,0);','return 1;',1),('skip range','(uint64_t)lp<wp','0',3),('false success','return f_InvalidateRect(w->handle,0,0);','f_InvalidateRect(w->handle,0,0);return 1;',4)]:
  if old and dispatch.count(old)!=1:raise RuntimeError(label)
  p.write_text(main.replace('DISPATCH',dispatch.replace(old,new)))
  subprocess.run(['clang',p,'-o',p.with_suffix('.exe')],check=True)
  result=subprocess.run([p.with_suffix('.exe')]).returncode
  print(label,result)
  if result!=code:raise RuntimeError(label)

