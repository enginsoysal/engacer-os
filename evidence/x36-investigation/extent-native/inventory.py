from pathlib import Path
import tempfile,hashlib,subprocess,re,json
import sys
if not __debug__: raise RuntimeError('Assertions required')
exe=sys.argv[2] if len(sys.argv)>2 else '7z'
work=Path(__file__).resolve().parent
sets=[]
root=work.parents[2]
def source(path):
 return subprocess.check_output(['git','show','d4e4ed507cf29714a8acf4e26eff0d1c82791e2c:'+path],cwd=root).decode('utf-8')
apis=source('kernel/windows8/pe32_apis1410.inc')
a64=source('user/windows8/api.c')
sha=lambda b:hashlib.sha256(b).hexdigest()
refs=json.loads((work/'vendor/reference.json').read_bytes())
for name in ('firefox','thunderbird'):
 src=Path(sys.argv[1])/(name+'.msi')
 ref=refs['seal'+name]
 assert sha(src.read_bytes())==ref['msi']
 with tempfile.TemporaryDirectory() as d:
  helper=Path(d)/'archive.7z'
  stream=subprocess.check_output([exe,'x','-so',src,'Binary.WrappedExe'])
  assert sha(stream)==ref['stream']
  helper.write_bytes(stream[stream.index(bytes.fromhex('377abcaf271c')):])
  del stream
  target=Path(d)/'setup.exe'
  target.write_bytes(subprocess.check_output([exe,'x','-so',helper,'setup.exe']))
  print(name,target.stat().st_size,sha(target.read_bytes()),flush=True)
  out=subprocess.check_output(['llvm-readobj','--coff-imports',target],text=True)

  current=set()

  for block in out.split('Import {')[1:]:
   dll=re.search(r'Name: (\S+)',block)[1].lower()
   lib={'advapi32.dll':1,'kernel32.dll':0}.get(dll)
   names=re.findall(r'Symbol: (\S+)',block)
   entries=[n for n in names if lib is None or not re.search(r'\{"'+re.escape(n)+r'",\s*\d+,\s*'+str(lib)+r'\}',apis)]
   matched=[n for n in entries if 'API8('+n+',' in a64]
   print(dll,len(names),len(entries),len(matched),*entries)
   current.update((dll,n) for n in entries)
  sets.append(current)
  print(name,len(current))
print('symmetric difference',sets[0]^sets[1])
