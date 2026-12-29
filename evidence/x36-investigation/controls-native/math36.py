from pathlib import Path
import tempfile,subprocess,random,hashlib
source=Path('include/engine/progress36.h')
print('header',hashlib.sha256(source.read_bytes()).hexdigest())
rng=random.Random(36011)
rows=[(0,100,50,400),(-2147483648,2147483647,-1,16384),(10,9,10,3),(0,0,1,1)]
for _ in range(30000):
 a,b=sorted([rng.randrange(-2**31,2**31) for _ in range(2)])
 rows.append((a,b,rng.randrange(-2**31,2**31),rng.randrange(16385)))
expected=[0 if b<=a or p<=a else n if p>=b else (p-a)*n//(b-a) for a,b,p,n in rows]
data=''.join('%s %s %s %s\n'%r for r in rows).encode()
with tempfile.TemporaryDirectory() as d:
 d=Path(d)
 for mutant in (False,True):
  text=source.read_text()
  if mutant:text=text.replace('span<=area','span<area')
  (d/'math.c').write_text(text+'''
#include <stdio.h>
int main(void){
 int a,b,p;unsigned pixels;
 while(scanf("%d%d%d%u",&a,&b,&p,&pixels)==4)printf("%u\\n",progress_extent36(a,b,p,pixels));
 return 0;
}
''')
  subprocess.run(['clang','-O2','math.c','-o','math.exe'],check=True,cwd=d)
  got=list(map(int,subprocess.check_output([d/'math.exe'],input=data).split()))
  assert len(got)==len(rows)
  errors=sum(x!=y for x,y in zip(got,expected))
  print('mutant',mutant,'cases',len(rows),'mismatches',errors)
  if bool(errors)!=mutant:raise RuntimeError('unexpected geometry result')


