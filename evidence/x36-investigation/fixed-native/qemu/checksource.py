from pathlib import Path
import tempfile,hashlib,subprocess,json,sys,struct
w=Path(__file__).parent
msi=Path(sys.argv[1]).resolve()
ref=json.loads((w/'reference.json').read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
if not __debug__:raise ValueError()
assert sha(msi.read_bytes())==ref['msi']
with tempfile.TemporaryDirectory() as tmp:
    subprocess.run(['C:/Program Files/7-Zip/7z.exe','x','-y',msi,'Binary.WrappedExe','-o'+tmp],stdout=subprocess.DEVNULL,check=True)
    b=(Path(tmp)/'Binary.WrappedExe').read_bytes()
assert sha(b)==ref['stream'] and len(b)==ref['streamBytes']
pe=int.from_bytes(b[60:64],'little')
assert b[pe:pe+6]==b'PE\0\0L\x01' and b[pe+24:pe+26]==b'\x0b\x01'
n=struct.unpack_from('<H',b,pe+6)[0]
start=pe+24+struct.unpack_from('<H',b,pe+20)[0]
rows=[]
for i in range(n):
    key,sz,rva,flags=struct.unpack_from('<8sII20xI',b,start+40*i)
    rows.append(dict(name=key.rstrip(b'\0').decode(),size=sz,rva=hex(rva),flags=hex(flags),WX=(flags&0xa0000000)==0xa0000000))
assert any(row['WX'] for row in rows)
print(json.dumps(dict(msi=ref['msi'],payload=sha(b),machine='i386',sections=rows),indent=2))

