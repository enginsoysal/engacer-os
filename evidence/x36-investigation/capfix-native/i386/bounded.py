from pathlib import Path
import tempfile,hashlib,subprocess,sys,json,ctypes as c
w=Path(__file__).parent
msi=Path(sys.argv[1])
case=json.loads((w/'vri32/fixtures.json').read_bytes())['vriqa']
def extract(src,dst):
 subprocess.run([sys.argv[2],'x','-y','-o'+str(dst),src],stdout=subprocess.DEVNULL,check=True)
assert hashlib.sha256(msi.read_bytes()).hexdigest()==case['sha256']
with tempfile.TemporaryDirectory() as d:
 t=Path(d)
 extract(msi,t)
 extract(t/'PayloadCab',t/'bin')
 p=t/'bin/Payload0'
 assert hashlib.sha256(p.read_bytes()).hexdigest()==case['files']['vriqa.exe']
 f=p.with_suffix('.exe')
 p.rename(f)
 api=c.windll.version
 k=c.windll.kernel32
 n=api.GetFileVersionInfoSizeW(str(f),None)
 out=[]
 for size in (8,json.loads((w/'vri32/windows.json').read_bytes())['raw'],n):
    b=c.create_string_buffer(n+128)
    k.SetLastError(0)
    rc=api.GetFileVersionInfoW(str(f),0,size,b)
    out.append(dict(capacity=size,result=rc,error=k.GetLastError(),prefix=b.raw[:8].hex(),preserved=not any(b.raw[size:])))
 print(out)
 f=w/'bounded.json'
 if f.exists():assert out==json.loads(f.read_bytes())
 else:f.write_text(json.dumps(out,indent=2))


