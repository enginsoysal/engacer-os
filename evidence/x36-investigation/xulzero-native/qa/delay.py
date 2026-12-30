from slots import *
import re
def parse_delays(p):
    data=subprocess.check_output(['llvm-readobj','--coff-imports',str(p)],text=True)
    parsed=[]
    for group in re.findall(r'^DelayImport \{\n(.*?)^\}',data,re.M|re.S):
        dll=re.search(r'^  Name: (.*?)$',group,re.M)[1]
        if dll.lower()=='advapi32.dll':
            syms=re.findall(r'^    Symbol: ([^ ]+) ',group,re.M)
            assert syms,group[:255]
            if 'GetSecurityInfo' in syms:parsed.append([dll,'GetSecurityInfo',syms.index('GetSecurityInfo')])
    return parsed
def main_delay():
    ref=json.loads((w/'reference.json').read_bytes())
    msi=Path(sys.argv[1])
    assert hashlib.sha256(msi.read_bytes()).hexdigest()==ref['msi']
    d={}
    with tempfile.TemporaryDirectory() as t:
        def extract(src,*names):
            subprocess.run([sys.argv[2],'x','-y','-o'+t,src,*names],check=True,stdout=subprocess.DEVNULL)
        extract(msi,'Binary.WrappedExe')
        exe=Path(t)/'Binary.WrappedExe'
        assert hashlib.sha256(exe.read_bytes()).hexdigest()==ref['stream']
        files=json.loads((w/'slots.json').read_bytes())
        assert len(files)==35
        extract(exe,*['core/'+k for k in files])
        for k,r in files.items():
            f=Path(t)/'core'/k
            assert hashlib.sha256(f.read_bytes()).hexdigest()==r['hash']
            symbols=parse_delays(f)
            if symbols:d[k]=symbols
    print(d)
    if d:
        path=w/'delay.json'
        if path.exists():assert d==json.loads(path.read_bytes())
        else:path.write_text(json.dumps(d,indent=2))
if __name__=='__main__':main_delay()
