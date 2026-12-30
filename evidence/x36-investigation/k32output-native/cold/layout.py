from pathlib import Path
w=Path(__file__).parent
import json,tempfile,subprocess,sys,struct,hashlib
ref=json.loads((w/'reference.json').read_bytes())
def sha(path):
 with path.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
def extract(src,dst,*args):
 subprocess.run([sys.argv[2],'x','-y','-o'+str(dst),src,*args],stdout=subprocess.DEVNULL,check=True)
msi=Path(sys.argv[1])
assert sha(msi)==ref['msi']
rows={}
with tempfile.TemporaryDirectory(dir=w) as t:
 extract(msi,t,'Binary.WrappedExe')
 exe=Path(t)/'Binary.WrappedExe'
 assert sha(exe)==ref['stream']
 dst=Path(t)/'contents'
 extract(exe,dst,'core/firefox.exe','core/mozglue.dll')
 for name in ['core/firefox.exe','core/mozglue.dll']:
    path=dst/name
    assert sha(path)==ref['items'][name]['sha256']
    b=path.read_bytes()
    u=lambda f,n:struct.unpack_from('<'+f,b,n)[0]
    pe=u('I',60)
    opt=pe+24
    assert b[pe:pe+4]==b'PE\0\0' and u('H',opt)==0x20b
    image=u('I',opt+56)
    reloc,size=struct.unpack_from('<II',b,opt+112+8*5)
    sect=opt+u('H',pe+20)
    text=[[u('I',s+12),u('I',s+8)] for s in range(sect,sect+40*u('H',pe+6),40) if u('I',s+36)&0x20000000]
    rows[name]=dict(size=image,reloc_rva=reloc,reloc_size=size,code_ranges=text)
print(rows)
p=w/'layout.json'
if p.exists():assert rows==json.loads(p.read_bytes())
else:p.write_text(json.dumps(rows,indent=2))
