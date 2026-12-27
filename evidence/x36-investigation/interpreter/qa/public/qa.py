"""Run from source checkout: python -B .../qa.py FIREFOX_WRAPPED_EXE THUNDERBIRD_WRAPPED_EXE"""
from pathlib import Path
import tempfile,subprocess,sys,hashlib,random,json,shutil
if not __debug__:raise RuntimeError('No -O')
w=Path(__file__).resolve().parent
def sha(f):
    with f.open('rb') as fp:return hashlib.file_digest(fp,'sha256').hexdigest()
def run(a):
    subprocess.run(a,cwd=d,check=True,timeout=60)
k=Path('user/windows8').resolve()
e=Path('third_party/libx86emu').resolve()
port=Path('third_party/libx86emu-port').resolve()
inc=Path('include').resolve()
vendors={'firefox':'a33f62ee551ff8308edee0eb4078a14e3190d6da230c735317b1f390662c1816','thunderbird':'63a7035b1d1114791055ae0d138cd34411650383bb72766b6ce4d846fc66cae2'}
sources=[k/'interpret36.c',k/'interpret36.h',inc/'engine/winpe32_1410.h',inc/'engine/base.h',*sorted(e.glob('*.c')),*sorted((e/'include').glob('*.h'))]
print(subprocess.check_output(['clang','--version'],text=True).splitlines()[0])
pins={f:sha(f) for f in sources}
for f in sources: print(pins[f],f.relative_to(Path.cwd()).as_posix())
vendor_paths=[Path(x).resolve() for x in sys.argv[1:]]
assert len(vendor_paths)==2
for (name,digest),f in zip(vendors.items(),vendor_paths):
    assert sha(f)==digest
    print(name,digest,f.stat().st_size)
def host():
    run(['clang','-D_CRT_SECURE_NO_WARNINGS','-O2','-Werror','-std=c17','-I.',*common,w/'host.c','interpret36.c',*objs,'-o','host.exe'])
def call(path,mode=0,fail=0):
    p=subprocess.run([str(d/'host.exe'),str(path),str(mode),str(fail)],cwd=d,timeout=20,capture_output=True,text=True)
    if p.returncode:raise RuntimeError((p.returncode,p.stderr))
    return json.loads(p.stdout)
with tempfile.TemporaryDirectory() as tmp:
    d=Path(tmp)
    (d/'engine').mkdir()
    hdr=inc/'engine/winpe32_1410.h'
    shutil.copyfile(hdr,d/'engine/winpe32_1410.h')
    shutil.copyfile(k/'interpret36.c',d/'interpret36.c')
    common=['-I',inc,'-I',k,'-I',e]
    objs=[]
    for f in sorted(e.glob('*.c')):
        obj=f.stem+'.obj'
        run(['clang','-O2','-std=c17','-DDEBUG=0','-I',e,'-c',f,'-o',obj])
        objs.append(obj)
    host()
    for name,f in zip(vendors,vendor_paths):
        obs=call(f,1)
        print(name,obs,flush=True)

        assert (obs['native'],obs['data'],obs['mixed'],obs['status'],obs['symbol'],obs['module'],obs['calls'],obs['live'],obs['fault'])==(0,1,2,50,'LoadLibraryA','KERNEL32.DLL',1,0,0) and obs['steps']>0
        assert sha(f)==vendors[name]
    (d/'q.def').write_text('LIBRARY KERNEL32.dll\nEXPORTS\nlstrlenA@4\nGetProcAddress@8\nExitProcess@4\n')
    run(['llvm-dlltool','--kill-at','-m','i386','-d','q.def','-l','q.lib'])
    rng=random.Random(361023)
    cases={}
    for i in range(4):
        seed=rng.randrange(2000,65535)
        a,b=[rng.randrange(4,110) for j in range(2)]
        code='#define SEED %du\n#define FIRST "%s"\n#define SECOND L"%s"\n'%(seed,'u'*a,'X'*b)
        (d/'probe.c').write_text(code+(w/'guest.c').read_text())
        cc=['clang','-target','i686-pc-windows-msvc','-O1','-ffreestanding','-mno-sse','-mno-sse2','-fno-stack-protector','-Werror','-c','probe.c','-o','p.obj']
        link=['lld-link','/entry:entry','/subsystem:console','/nodefaultlib','/timestamp:0','p.obj','q.lib']
        run(cc)
        name='probe%d.exe'%i
        run([*link,'/out:'+name])
        cases[name]=(a*257+b*31)^seed
        print(name,sha(d/name),'seed',seed,'lengths',a,b,'expected',cases[name])
        if i==0:
            run([*link,'/section:.text,ERW','/out:mixed.exe'])
            run([*link,'/section:.data,ERW','/out:mixeddata.exe'])
            for label,flags in [('plain',[]),('text',['/section:.text,ERW']),('data',['/section:.data,ERW'])]:
                dll=label+'.dll'
                run([*link,'/dll',*flags,'/out:'+dll])
                obs=call(dll,5)
                print(dll,sha(d/dll),obs)
                assert obs=={'nativeDll':int(label=='plain'),'nativeExe':0}
            run([*cc,'-DDIRECT'])
            run([*link,'/out:direct.exe'])
            cases['direct.exe']=seed*17+103
            (d/'truncated.exe').write_bytes((d/name).read_bytes()[:32])
    def check(label,obs,**expected):
        expected['live']=0
        if not all(obs[k]==v for k,v in expected.items()):raise ValueError(label,obs,expected)
        if not mut:print(label,obs)
    def tests():
        for m in ['mixed.exe','mixeddata.exe']:
            check('mixed native '+m,call(m),native=0,data=1,mixed=1,status=0,exit=cases['probe0.exe'])
        check('direct',call('direct.exe'),native=1,data=1,status=0,exit=cases['direct.exe'],calls=0)
        for i in range(4):
            n='probe%d.exe'%i
            check(n,call(n),native=1,data=1,mixed=0,status=0,exit=cases[n],trace='lstrlenA,GetProcAddress,lstrlenW,ExitProcess',short=2,calls=4)
        check('short image',call('truncated.exe'),native=0,data=0,status=193,calls=0)
        check('bridge refusal',call('probe0.exe',1),status=50,calls=1,exit=0)
        check('nonadvancing callback',call('probe0.exe',2),status=50,calls=1,exit=0)
        check('injected read',call('probe0.exe',3),status=1117,calls=0,injectedRead=1,exit=0)
        check('invalid bridge',call('probe0.exe',4),status=87,calls=0,allocs=0)
        for i in range(1,5):check('out of memory '+str(i),call('probe0.exe',0,i),status=8,calls=0,exit=0)
    mut=False
    tests()
    print('Host cases completed')


    mut=True
    mutations=[
        ('mixed native mixed.exe','interpret36.c','return p->image+off;','return 0;'),
        ('mixed native mixed.exe','interpret36.c','h,0,1)||h->preferred','h,0,0)||h->preferred'),
        ('mixed native mixed.exe','interpret36.c','result->exit_code=code;','result->exit_code=0;'),
        ('direct','interpret36.c','terminate36(p,cpu->x86.R_EAX);','terminate36(p,0);'),
        ('mixed native mixed.exe','interpret36.c','if(p->imports)free8(p->imports);',''),
        ('nonadvancing callback','interpret36.c','c->x86.R_EIP==p->result->pc)return 50;','c->x86.R_EIP==p->result->pc)return 0;'),
        ('injected read','interpret36.c','p->image,h->headers))return 1117;','p->image,h->headers))return 50;'),
        ('out of memory 1','interpret36.c','if(!p)return 8;','if(!p)return 50;'),
        ('invalid bridge','interpret36.c','!bridge||!result)return 87;','!bridge||!result)return 50;'),
        ('direct','engine/winpe32_1410.h','return win_pe32_parse_kind25(read,context,length,image,0);','return 0;'),
    ]
    for label,unit,old,new in mutations:
        path=d/unit
        original=path.read_bytes()
        assert original.count(old.encode())==1,old
        path.write_bytes(original.replace(old.encode(),new.encode()))
        try:
            host()
            try:tests()
            except ValueError as ex:
                if ex.args[0]!=label:raise
                print('rejected mutation',unit,old,'=>',new,'at',label,flush=True)
            else:raise RuntimeError(('mutation accepted',label))
        finally:path.write_bytes(original)
    assert all(sha(f)==h for f,h in pins.items()),'Source changed during run'
    print('Rejected',len(mutations),'temporary mutations. Host callbacks only. No ISO or QEMU.')


