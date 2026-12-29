"""Independent byte-order oracle for the shared COLORREF conversion and alpha decision."""
from pathlib import Path
import tempfile,subprocess,random,struct
rng=random.Random(360112)
cases=[]
def bgr(color):
    return int.from_bytes(color.to_bytes(4,'little')[:3],'big')
for i in range(4096):
    first=rng.getrandbits(32)
    color=rng.randrange(1<<24)
    mask=[color,0xff000000,0xffffffff][i%3]
    target=first&0xffffff if mask==0xff000000 else bgr(mask)
    for pixel in (target,target^1,rng.getrandbits(32)):
        expected=(pixel&0xffffff)|(0 if mask!=0xffffffff and (pixel&0xffffff)==target else 0xff000000)
        cases.append((mask,first,pixel,expected))
with tempfile.TemporaryDirectory() as d:
    work=Path(d)
    source=Path('include/engine/image-mask36.h').read_text()
    for old,new in (('',''),('((mask&255)<<16)','(mask&255)'),('value&0xffffffu:value|','value|0xff000000u:value|')):
        if old:assert old in source
        code=source.replace(old,new) if old else source
        (work/'test.c').write_text(code+'''
#include <stdio.h>
int main(void){
 unsigned m,f,p;
 while(scanf("%u %u %u",&m,&f,&p)==3)
    printf("%u\\n",mask_pixel36(p,m,mask_color36(m,f)));
 return 0;
}
''')
        subprocess.run(['clang','-D_CRT_SECURE_NO_WARNINGS','-O2','test.c','-o','test.exe'],cwd=work,check=True)
        data=''.join('%d %d %d\n'%case[:3] for case in cases).encode()
        got=subprocess.check_output([work/'test.exe'],input=data).split()
        assert len(got)==len(cases)
        bad=sum(int(v)!=c[3] for v,c in zip(got,cases))
        print(old or 'production',len(cases),'mismatches',bad)
        if bool(old)!=bool(bad):raise ValueError('mutation check failed')

