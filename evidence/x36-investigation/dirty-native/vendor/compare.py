from pathlib import Path
import tempfile,hashlib,subprocess,re,sys,json
if not __debug__:raise RuntimeError('No -O')
w=Path(__file__).parent
exe='C:/Program Files/7-Zip/7z.exe'
sha=lambda b:hashlib.sha256(b).hexdigest()
refs=json.loads((w/'reference.json').read_bytes())
for name in ('firefox','thunderbird'):
 src=Path(sys.argv[1])/(name+'.msi')
 ref=refs['seal'+name]
 assert sha(src.read_bytes())==ref['msi']
 candidates=list(w.glob(name+'-transient-*.json'))
 if not candidates:continue
 files=[]
 for f in candidates:
    for p,pair in json.loads(f.read_bytes())['files'].items():files.append((f.name,p,pair))
 with tempfile.TemporaryDirectory() as d:
  helper=Path(d)/'archive.7z'
  stream=subprocess.check_output([exe,'x','-so',src,'Binary.WrappedExe'])
  assert sha(stream)==ref['stream']
  helper.write_bytes(stream[stream.index(bytes.fromhex('377abcaf271c')):])
  del stream
  entries=[(f,re.split('/7zS[0-9A-Fa-f]+/',p)[1],pair) for f,p,pair in files]
  assert len(entries)==len(files)
  assert all(re.fullmatch(r'core/[\w. -]+(/[\w. -]+)*',p) and '..' not in p for f,p,pair in entries)
  for filename,path,(size,digest) in sorted(entries):
   prefix=hashlib.sha256()
   h=hashlib.sha256()
   n=0
   with subprocess.Popen([exe,'x','-so',helper,path],stdout=subprocess.PIPE) as cmd:
    while data:=cmd.stdout.read(1024*1024):
        if n<size:prefix.update(data[:size-n])
        h.update(data)
        n+=len(data)
   assert cmd.returncode==0
   print(filename,path,n,h.hexdigest(),size,digest,prefix.hexdigest(),'complete' if size==n else 'partial',flush=True)
   assert size<=n and digest==prefix.hexdigest(),path

