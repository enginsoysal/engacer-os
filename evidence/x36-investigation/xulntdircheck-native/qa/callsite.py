from pathlib import Path
w=Path(__file__).parent
import hashlib,struct,json,sys,tempfile,subprocess
from slots import parse
ref=json.loads((w/'reference.json').read_bytes())
def extract(src,dst,*args):
    subprocess.run([sys.argv[2],'x','-y','-o'+str(dst),src,*args],stdout=subprocess.DEVNULL,check=True)
msi=Path(sys.argv[1])
assert hashlib.sha256(msi.read_bytes()).hexdigest()==ref['msi']
with tempfile.TemporaryDirectory() as t:
    extract(msi,t,'Binary.WrappedExe')
    exe=Path(t)/'Binary.WrappedExe'
    assert hashlib.sha256(exe.read_bytes()).hexdigest()==ref['stream']
    extract(exe,t,'core/firefox.exe')
    data=(Path(t)/'core/firefox.exe').read_bytes()
    info=parse(data)
    assert info==json.loads((w/'slots.json').read_bytes())['firefox.exe']
    def i(fmt,p):return struct.unpack_from('<'+fmt,data,p)[0]
    pe=i('I',60)
    op=pe+24
    table=op+i('H',pe+20)
    n=i('H',pe+6)
    def offset(rva):
        for j in range(n):
            sec=table+40*j
            pos=i('I',sec+12)
            if pos<=rva<pos+i('I',sec+16):
                return rva-pos+i('I',sec+20)
        raise ValueError(f'not file-backed: {rva}')
    ret=0x2d7e7
    if data[offset(ret)-6:offset(ret)-4]==b'\xff\x15':
        iat=ret+i('i',offset(ret)-4)
    elif data[offset(ret)-5]==0xe8:
        thunk=ret+i('i',offset(ret)-4)
        assert data[offset(thunk):offset(thunk)+2]==b'\xff\x25'
        iat=thunk+6+i('i',offset(thunk)+2)
    else:raise ValueError('not an ordinary imported call')
    matches=[]
    p=offset(i('I',op+120))
    for j,(dll,names) in enumerate(info['imports']):
        first=i('I',p+j*20+16)
        k=(iat-first)//8
        if 0<=k<len(names) and first+8*k==iat:matches.append([ret,iat,j,k,dll,names[k]])
    assert len(matches)==1
    print(matches)
    path=w/'callsite.json'
    if path.exists():assert matches==json.loads(path.read_bytes())
    else:path.write_text(json.dumps(matches))
