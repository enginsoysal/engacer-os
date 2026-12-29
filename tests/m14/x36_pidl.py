from pathlib import Path
import tempfile,subprocess
root=Path(__file__).resolve().parents[2]
header=(root/'include/engine/winpidl36.h').read_text('utf8')
test=r"""
#include <string.h>
#include <stdio.h>
#define C(x) if(!(x)){printf("rejected %d %s\n",__LINE__,#x);return 1;}
int main(void){
 struct { unsigned left;folder_item36 item;unsigned right; } storage={17,{0},23};
 folder_item36 *x=&storage.item;
 C(!folder_pack36(x))
 for(unsigned n=1;n<260;n++){
  memset(x,0x55,sizeof(*x));
  x->path[n]=0;
  unsigned bytes=folder_pack36(x);
  C(bytes==8+2*n&&x->size==bytes-2)
  C(folder_parse36(x,bytes)==2*n+2)
  C(!folder_parse36(x,bytes-2))
  C(!folder_parse36(x,bytes+1))
  x->size-=2;C(!folder_parse36(x,bytes)) x->size+=2;
  x->tag=0;C(!folder_parse36(x,bytes))
  x->tag=0x3645;
  x->path[n]=1;C(!folder_parse36(x,bytes))
  x->path[n]=0;
  if(n==259)x->end=9;else x->path[n+1]=9;
  C(!folder_parse36(x,bytes))
  C(storage.left==17&&storage.right==23)
 }
 memset(x,1,sizeof(*x));C(!folder_pack36(x))
 C(!strcmp(folder_suffix36(5),"/Documents")&&!folder_suffix36(127))
 puts("259 lengths, outer guards, item and list terminators verified");
}
"""
cases=[('',''),('item->tag!=0x3645','0'),('item->size+2u!=bytes','0'),
       ('item->path[units-1]||',''),('item->end:item->path[units]','0:item->path[units]'),
       ('item->end:item->path[units]','item->end:0'),('n==260','n==259'),
       ('/Documents','/Desktop')]
with tempfile.TemporaryDirectory() as d:
 p=Path(d)
 for i,(before,after) in enumerate(cases):
  if before and header.count(before)!=1:raise ValueError(before)
  (p/'trial.c').write_text('#include <stdint.h>\n'+header.replace(before,after)+test)
  subprocess.run(['clang','-std=c11','trial.c','-o','trial.exe'],cwd=p,check=True)
  result=subprocess.run([p/'trial.exe'],capture_output=True,text=True,timeout=10)
  if result.returncode!=int(i!=0) or (i and 'rejected' not in result.stdout):raise ValueError(i,result)
  print(i,result.stdout.strip())
