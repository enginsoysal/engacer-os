"""Differential host checks of numeric conversion alone, from the source root."""
from pathlib import Path
import tempfile,random,subprocess
src=Path('user/windows8/profile36.inc').read_text()
space=next(line for line in src.splitlines() if line.startswith('static int ini_space36('))
body=src[src.index('static unsigned ini_integer36('):src.index('static unsigned INICALL f_GetPrivateProfileIntW(')]
prefix='#include <stdint.h>\n#include <stdio.h>\ntypedef uint16_t iw36;\n'+space+'\n'
trial=r'''
int main(void){
 char row[1024];iw36 text[1024];
 while(fgets(row,sizeof(row),stdin)){
  unsigned n=0;
  while(row[n]&&row[n]!='\n'&&row[n]!='\r'){text[n]=(uint8_t)row[n];++n;}
  text[n]='9';
  printf("%u\n",ini_integer36(text,n));
 }
 return ferror(stdin);
}
'''
rng=random.Random(361136)
data=[('0',0),('bad',0),('  -0xFF',0xffffff01),('+012',12),('0b11',3),('0o20',16),('4294967296',0)]
for i in range(4096):
    v=rng.getrandbits(i%160+1)
    fmt,prefix_n=rng.choice([('d',''),('X','0x'),('o','0o'),('b','0B')])
    sign=rng.choice(['+','-',''])
    data.append((' \t'+sign+prefix_n+format(v,fmt)+rng.choice(['','!',' ignored']),(-v if sign=='-' else v)&0xffffffff))
inputs='\n'.join(x for x,_ in data)+'\n'
with tempfile.TemporaryDirectory() as work:
    for old,new in (('',''),('0u-value','value'),('base=16','base=10'),('digit>=base','digit>base'),('i<n;++i','i<=n;++i'),('value*base','value*10')):
        if old and body.count(old)!=1:raise RuntimeError(old)
        f=Path(work)/'trial.c'
        f.write_text(prefix+body.replace(old,new)+trial)
        exe=Path(work)/'trial.exe'
        subprocess.run(['clang','-O2',f,'-o',exe],check=True)
        got=subprocess.run([exe],input=inputs,text=True,capture_output=True,check=True)
        values=list(map(int,got.stdout.split()))
        if len(values)!=len(data):raise RuntimeError('output count')
        wrong=sum(v!=expected for v,(_,expected) in zip(values,data))
        if bool(wrong)!=bool(old):raise RuntimeError((old,wrong))
        print(len(values),old or 'original',wrong)
