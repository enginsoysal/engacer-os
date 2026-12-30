from archive import *
import re
def parse(f):
 x=subprocess.check_output(['llvm-readobj','--coff-imports',str(f)]).decode()
 imports={}
 for m in re.finditer(r'^(Import|DelayImport) \{\n(.*?)^\}',x,re.M|re.S):
    label=m[1]+' '+re.search(r'Name: ([^\s]+)',m[2])[1].lower()
    syms=re.findall('Symbol: (.*)',m[2])
    if not syms:raise ValueError(label)
    imports.setdefault(label,[]).extend([v.split(' (')[0] if not v.startswith('(') else '#'+v.strip('()') for v in syms])
 return dict(sha256=sha(f),machine=re.search('Arch: ([^\\s]+)',x)[1],imports=imports)
msi=Path(sys.argv[1])
ref=json.loads((w/'reference.json').read_bytes())
assert sha(msi)==ref['msi']
def extract(src,dst,*args):
 subprocess.run([sys.argv[2],'x','-y','-o'+str(dst),src,*args],stdout=subprocess.DEVNULL,check=True)
with tempfile.TemporaryDirectory(dir=w) as t:
 extract(msi,t,'Binary.WrappedExe')
 exe=Path(t)/'Binary.WrappedExe'
 assert sha(exe)==ref['stream']
 dst=Path(t)/'contents'
 extract(exe,dst)
 rows={}
 for f in sorted([*dst.rglob('*.exe'),*(dst/'core'/name for name in ['vcruntime140.dll','vcruntime140_1.dll','msvcp140.dll','mozglue.dll','msvcp140_atomic_wait.dll'])]):
    name=f.relative_to(dst).as_posix()
    row=parse(f)
    assert row['sha256']==ref['items'][name]['sha256']
    rows[name]=row
    print(name,row['machine'],sum(map(len,row['imports'].values())))
 (w/'imports.json').write_text(json.dumps(rows,indent=2))



