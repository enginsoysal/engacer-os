from pathlib import Path
import tempfile,hashlib,subprocess,sys,json,struct
w=Path(__file__).parent
def sha(f):
 with f.open('rb') as h:return hashlib.file_digest(h,'sha256').hexdigest()
def get(msi,seven):
 def extract(source,dest,*args):
    subprocess.run([seven,'x','-y','-o'+str(dest),source,*args],stdout=subprocess.DEVNULL,check=True)
 assert sha(msi)=='6dc28633cbd77cb1d044f339185cd467dda39397e4bcca942bfb0ddb2360c681'
 with tempfile.TemporaryDirectory(dir=w) as t:
    extract(msi,t,'Binary.WrappedExe')
    exe=Path(t)/'Binary.WrappedExe'
    assert sha(exe)=='a33f62ee551ff8308edee0eb4078a14e3190d6da230c735317b1f390662c1816'
    dst=Path(t)/'image'
    extract(exe,dst)
    items={f.relative_to(dst).as_posix():dict(size=f.stat().st_size,sha256=sha(f)) for f in sorted(dst.rglob('*')) if f.is_file()}
    b=(dst/'core'/'firefox.exe').read_bytes()
    i=struct.unpack_from('<I',b,60)[0]
    assert b[i:i+4]==b'PE\0\0' and struct.unpack_from('<H',b,i+4)[0]==0x8664
    assert len(items)==76
    return dict(items=items,msi=sha(msi),stream=sha(exe),machine='AMD64',entry=struct.unpack_from('<Q',b,i+48)[0]+struct.unpack_from('<I',b,i+40)[0])
if __name__=='__main__':
 assert __debug__
 r=get(Path(sys.argv[1]),sys.argv[2])
 print(len(r['items']),hex(r['entry']),r['items']['core/firefox.exe'])
 p=w/'reference.json'
 if p.exists():assert r==json.loads(p.read_bytes())
 else:p.write_text(json.dumps(r,indent=2))


