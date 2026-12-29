"""Test the shared invalidation bounding box against a small exhaustive pixel grid."""
from pathlib import Path
import tempfile,subprocess,random
r=random.Random(360113)
cases=[];expected=[]
for trial in range(1100):
    width,height=r.randrange(1,32),r.randrange(1,32)
    pixels=set()
    for i in range(5):
        a,b,c,d=(r.randrange(-10,43) for _ in range(4))
        cases.append((not i,width,height,a,b,c,d))
        pixels.update((x,y) for x in range(width) for y in range(height) if a<=x<c and b<=y<d)
        if pixels:
            xs,ys=zip(*pixels)
            expected.append((min(xs),min(ys),max(xs)+1-min(xs),max(ys)+1-min(ys)))
        else:expected.append((0,0,0,0))
with tempfile.TemporaryDirectory() as d:
    p=Path(d)
    casebytes=''.join(' '.join(map(str,map(int,row)))+'\n' for row in cases).encode()
    for mutant in (False,True):
        code=Path('include/engine/paint36.h').read_text()
        if mutant:code=code.replace('if(valid){','if(0){')
        (p/'trial.c').write_text('#define W8_USER\n'+code+'''
#include <stdio.h>
int main(void){
 int reset,w,h,l,t,r,b,valid=0;
 wui_rect144 rect={0};
 while(scanf("%d%d%d%d%d%d%d",&reset,&w,&h,&l,&t,&r,&b)==7){
  if(reset){valid=0;rect=(wui_rect144){0};}
  valid|=extend_damage36(&rect,valid,w,h,l,t,r,b);
  printf("%d %d %d %d\\n",rect.x,rect.y,rect.width,rect.height);
 }
 return 0;
}
''')
        subprocess.run(['clang','-D_CRT_SECURE_NO_WARNINGS','-O2','-Iinclude',p/'trial.c','-o',p/'trial.exe'],check=True)
        got=[tuple(map(int,row.split())) for row in subprocess.check_output([p/'trial.exe'],input=casebytes).splitlines()]
        mismatch=sum(x!=y for x,y in zip(got,expected))
        print('mutant',mutant,'cases',len(got),'mismatch',mismatch)
        if len(got)!=len(expected) or bool(mismatch)!=mutant:raise ValueError('bad damage probe')

