from pathlib import Path
import tempfile,hashlib,subprocess,re,sys,json
if not __debug__:raise RuntimeError('No -O')
w=Path(__file__).parent
exe='C:/Program Files/7-Zip/7z.exe'
sha=lambda b:hashlib.sha256(b).hexdigest()
refs=json.loads((w/'reference.json').read_bytes())
for name,n in (('firefox',193),('thunderbird',199)):
 src=Path(sys.argv[1])/(name+'.msi')
 ref=refs['seal'+name]
 assert sha(src.read_bytes())==ref['msi']
 files=json.loads((w/(name+'-transient-'+str(n)+'.json')).read_bytes())['files']
 with tempfile.TemporaryDirectory() as d:
  helper=Path(d)/'archive.7z'
  stream=subprocess.check_output([exe,'x','-so',src,'Binary.WrappedExe'])
  assert sha(stream)==ref['stream']
  helper.write_bytes(stream[stream.index(bytes.fromhex('377abcaf271c')):])
  entries={re.split('/7zS[0-9A-Fa-f]+/',p)[1]:pair for p,pair in files.items()}
  assert len(entries)==len(files)
  assert all(re.fullmatch(r'core/[\w. -]+(/[\w. -]+)*',p) and '..' not in p for p in entries)
  dest=Path(d)/'sample'
  subprocess.run([exe,'x','-y',helper,'-o'+str(dest),*entries],stdout=subprocess.DEVNULL,check=True)
  for path,(size,digest) in entries.items():
   blob=(dest/path).read_bytes()
   assert (size,digest)==(len(blob),sha(blob)),path
  print(name,len(files),sum(v[0] for v in files.values()),'all bytes match')

