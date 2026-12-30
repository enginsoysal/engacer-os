from slots import *
import re
with tempfile.TemporaryDirectory() as t:
    m=Path(sys.argv[1])
    ref=json.loads((w/'reference.json').read_bytes())
    d=json.loads((w/'slots.json').read_bytes())
    assert hashlib.sha256(m.read_bytes()).hexdigest()==ref['msi']
    for src,path in [(m,'Binary.WrappedExe'),(Path(t)/'Binary.WrappedExe','core/xul.dll')]:
        subprocess.run([sys.argv[2],'x','-y','-o'+t,src,path],stdout=subprocess.DEVNULL,check=True)
    f=Path(t)/'core/xul.dll'
    assert hashlib.sha256(f.read_bytes()).hexdigest()==d['xul.dll']['hash']==ref['items']['core/xul.dll']['sha256']
    out=subprocess.check_output(['llvm-readobj','--coff-imports',str(f)],text=True)
    names=[]
    for group in re.findall(r'^Import \{\n(.*?)^\}',out,re.M|re.S):
        dll=re.search(r'Name: ([^\s]+)',group)[1]
        syms=[]
        for symbol in re.findall('Symbol: (.*)',group):
            if symbol.strip().startswith('('):syms.append('#'+symbol.strip().strip('()'))
            else:syms.append(symbol.split(' (')[0])
        names.append([dll,syms])
    assert names==d['xul.dll']['imports'],[(a[0],b[0],[(j,k) for j,k in zip(a[1],b[1]) if j!=k][:2]) for a,b in zip(names,d['xul.dll']['imports']) if a!=b][:3]
    print('llvm-readobj matches',len(names),'static descriptors with',sum(len(q) for _,q in names),'entries')
