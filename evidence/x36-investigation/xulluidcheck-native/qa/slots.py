from pathlib import Path
w=Path(__file__).parent
import hashlib,struct,json,sys,tempfile,subprocess
def parse(data):
    def i(fmt,p):return struct.unpack_from('<'+fmt,data,p)[0]
    def string(p):return data[p:data.index(b'\0',p,p+4096)].decode('ascii')
    assert data[:2]==b'MZ'
    pe=i('I',60)
    assert data[pe:pe+4]==b'PE\0\0' and i('H',pe+4)==0x8664
    op=pe+24
    assert i('H',op)==0x20b and i('I',op+108)>=2
    table=op+i('H',pe+20)
    n=i('H',pe+6)
    def offset(rva):
        for j in range(n):
            sec=table+40*j
            pos=i('I',sec+12)
            if pos<=rva<pos+i('I',sec+16):
                return rva-pos+i('I',sec+20)
        raise ValueError(f'not file-backed: {rva}')
    image=i('I',op+56)
    address=i('I',op+120)
    descriptors=[]
    if address:
        p=offset(address)
        while any(data[p:p+20]):
            assert p+20<=len(data)
            dll=string(offset(i('I',p+12)))
            th=offset(i('I',p) or i('I',p+16))
            syms=[]
            while (v:=i('Q',th)):
                syms.append(f'#{v&65535}' if v>>63 else string(offset(v)+2))
                th+=8
            descriptors.append([dll,syms])
            p+=20
    return {'size':image,'hash':hashlib.sha256(data).hexdigest(),'imports':descriptors}
def main():
    ref=json.loads((w/'reference.json').read_bytes())
    def extract(src,dst,*args):
        subprocess.run([sys.argv[2],'x','-y','-o'+str(dst),src,*args],stdout=subprocess.DEVNULL,check=True)
    msi=Path(sys.argv[1])
    assert hashlib.sha256(msi.read_bytes()).hexdigest()==ref['msi']
    d={}
    with tempfile.TemporaryDirectory() as t:
        extract(msi,t,'Binary.WrappedExe')
        exe=Path(t)/'Binary.WrappedExe'
        assert hashlib.sha256(exe.read_bytes()).hexdigest()==ref['stream']
        names=[k for k in ref['items'] if k.count('/')==1 and (k=='core/firefox.exe' or k.lower().endswith('.dll'))]
        assert len(names)==35
        extract(exe,t,*names)
        for k in sorted(names):
            b=(Path(t)/k).read_bytes()
            assert hashlib.sha256(b).hexdigest()==ref['items'][k]['sha256']
            d[k[5:]]=parse(b)
    out=w/'slots.json'
    if out.exists():assert d==json.loads(out.read_bytes())
    else:out.write_text(json.dumps(d,ensure_ascii=True,separators=(',',':')))
    print([(k,v['size'],len(v['imports']),sum(len(l) for _,l in v['imports'])) for k,v in d.items() if k=='xul.dll'])
if __name__=='__main__':main()
