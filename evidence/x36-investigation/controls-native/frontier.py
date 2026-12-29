"""Static table coverage only. Use with the archived source, never as a runtime proof."""
import ast,json,re,sys
from pathlib import Path
here=Path(__file__).resolve().parent
src=Path(sys.argv[1]) if len(sys.argv)>1 else here.parents[2]/'kernel/windows8/pe32_apis1410.inc'
s=src.read_text(encoding="utf-8-sig")
table=s.split("pe32_kernel1410[]={",1)[1].split("};",1)[0]
rows=re.findall(r'\{"([^"]+)",(\d+),(\d+)\}',table)
if len(rows)!=table.count('{'):raise ValueError("unparsed table entries")
limit=(int(re.search(r'#define PE32_DLL_RETURN25 UINT32_C\((0x\w+)\)',s)[1],16)-0x40000000)//16
print('Adapter slots used',len(rows),'first reserved slot',limit,'remaining',limit-len(rows))
providers={'kernel32.dll':0,'advapi32.dll':1,'msvcrt.dll':2,'oleaut32.dll':3,'shell32.dll':4,'ole32.dll':5}
build=ast.parse((src.parents[2]/'tools/build/m14_controls.py').read_text())
names=next(ast.literal_eval(n.value) for n in ast.walk(build) if isinstance(n,ast.Assign) and isinstance(n.targets[0],ast.Name) and n.targets[0].id=='names')
assert 'common==(i<2)' in s
def report(f):
 d=json.loads((f.parent/'supply.json').read_text())
 print(f.parent.name,d['setup'])
 total=0;missing=0
 for part in f.read_text().split('Import {')[1:]:
  lib=re.search(r'Name: (\S+)',part)[1].lower()
  symbols=re.findall(r'Symbol: (\S*) \((\d+)\)',part)
  if not symbols:raise ValueError(lib)
  available={name for name,argc,provider in rows if int(provider)==providers.get(lib)}
  if lib=='comctl32.dll':
   available.update(names[:2])
   if 'library,"comctl32.dll")&&n==17)return "InitCommonControls"' in s:
    symbols=[(name or '#'+ordinal,ordinal) for name,ordinal in symbols]
    available.add('#17')
  if lib=='user32.dll':available.update(names[2:])
  absent=[name or '#'+ordinal for name,ordinal in symbols if name not in available]
  print(f'{lib}: {len(absent)}/{len(symbols)} absent',', '.join(absent))
  total+=len(symbols);missing+=len(absent)
 print('Total absent',missing,'of',total)
files=sorted((here/'vendor').glob('*/imports.log'))
if len(files)!=2:raise ValueError("expected two original input inventories")
for f in files:report(f)

