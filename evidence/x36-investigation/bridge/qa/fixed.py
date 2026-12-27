"""Independent X36.11 host probes, run from Engacer source checkout."""
from pathlib import Path
import tempfile,hashlib,subprocess,sys,random,json,zipfile,io
if not __debug__:raise RuntimeError('No -O')
w=Path(__file__).resolve().parent
commit='ce752aadc58d999f8e0c36e16c24eddc5c559585'
def sha(f):return hashlib.sha256(f.read_bytes()).hexdigest()
def cut(s,a,b):
    i=s.index(a)
    return s[i:s.index(b,i)]
def run(args):subprocess.run(args,cwd=d,check=True,timeout=60)
def build():
    run(['clang','-D_CRT_SECURE_NO_WARNINGS','-O2','-Werror','-std=c17','-DENGINE_M14','-Iinclude','-Iuser/windows8','-Ithird_party/libx86emu','host.c','interpreter.c',*objs,'-o','observe.exe'])
def test(i):
    cp=subprocess.run([str(d/'observe.exe'),str(i)+'.exe',str(i)],cwd=d,capture_output=True,text=True,timeout=10)
    if cp.returncode==3:raise ValueError(cp.stderr.strip())
    if cp.returncode:raise RuntimeError((cp.returncode,cp.stderr))
    row=cp.stdout.strip().split()
    if len(row)!=14:raise RuntimeError(cp.stdout)
    keys='status exit live vm views wrongProviderCalls closed last checks imports steps openHandles translatedHandles'.split()
    values=dict(zip(keys,map(int,row[:-1])))
    values.update(lastImport=row[-1])
    if not mutation:print(i,values,flush=True)
    expected=dict(status={6:50,8:6,9:8}.get(i,0),exit=0 if i in (6,8,9) else seeds[i]+{1:55,2:42,3:55,10:94}.get(i,0),vm=0,views=0,closed=int(i in (1,3,4,9)))
    if i!=7:expected.update(live=0,openHandles=0,translatedHandles=0)
    if i in (4,5):expected['last']=8
    for key,v in expected.items():
        if values[key]!=v:raise ValueError((key,v,values[key]))
    if values['checks']<10 or not values['imports'] or not values['steps']:raise ValueError('incomplete')
    return values
print('commit',commit)
with tempfile.TemporaryDirectory() as tmp:
    d=Path(tmp)
    arc=subprocess.check_output(['git','archive','--format=zip',commit,'include','third_party/libx86emu',*['user/windows8/'+f for f in ('interpret36.c','interpret36.h','bridge36.c','bridge-files36.inc','providers145.inc')]])
    with zipfile.ZipFile(io.BytesIO(arc)) as z:z.extractall(d)
    k=d/'user/windows8';emu=d/'third_party/libx86emu'
    for f in sorted([*k.iterdir(),*emu.glob('*.c'),*(emu/'include').glob('*.h'),d/'include/engine/winmap146.h',d/'include/engine/windows8.h',d/'include/engine/winpe32_1410.h']):
        print(sha(f),f.relative_to(d).as_posix())
    assert sha(k/'bridge-files36.inc')=='da3b7417623fffd10e909849fe15010836860ea22f1ccf40ff477300eed3ea99'
    s=(k/'bridge36.c').read_text()
    files=(k/'bridge-files36.inc').read_text()
    files=cut(files,'typedef struct handle36',' case C36(FormatMessageW)')+cut(files,' case C36(CloseHandle):',' case C36(ReadFile):')+files[files.index(' case C36(CreateFileMappingA):'):]
    core=cut(s,'static struct {HANDLE module;','long long emu_time36')+cut(s,'static unsigned library36','typedef struct lock36')+cut(s,'static unsigned memory36',' if(op<=7||op==14)')+cut(s,' if(op==27)',' if(op>=15){')+' return 50;\n}\n'
    core=(w/'host.c').read_text().replace('/* FILE BRIDGE */',files).replace('/* MEMORY BRIDGE */',core)
    inter=(k/'interpret36.c').read_text()
    (d/'host.c').write_text(core);(d/'interpreter.c').write_text(inter)
    objs=[]
    for f in sorted(emu.glob('*.c')):
        obj=f.stem+'.obj'
        run(['clang','-O2','-std=c17','-DDEBUG=0','-I',emu,'-c',f,'-o',obj])
        objs.append(obj)
    build()
    defs='GetProcessHeap@0 HeapAlloc@12 HeapReAlloc@16 HeapSize@12 HeapFree@12 LocalAlloc@8 LocalSize@4 LocalFree@4 CreateFileMappingA@24 MapViewOfFile@20 UnmapViewOfFile@4 VirtualAlloc@16 VirtualFree@12 CloseHandle@4 FindClose@4'
    (d/'probe.def').write_text('LIBRARY KERNEL32.dll\nEXPORTS\n'+'\n'.join(defs.split())+'\n')
    run(['llvm-dlltool','--kill-at','-m','i386','-d','probe.def','-l','probe.lib'])
    rng=random.Random(3611)
    seeds={}
    mutation=False
    for i in range(1,11):
        seeds[i]=rng.randrange(300,60000)
        run(['clang','-target','i686-pc-windows-msvc','-O1','-ffreestanding','-mno-sse','-mno-sse2','-fno-stack-protector','-Werror','-c',w/'guest.c','-DMODE='+str(i),'-DSEED='+str(seeds[i]),'-o','p.obj'])
        n=str(i)+'.exe'
        run(['lld-link','/entry:entry','/subsystem:console','/nodefaultlib','/timestamp:0','p.obj','probe.lib','/out:'+n])
        print(n,sha(d/n),'seed',seeds[i],flush=True)
        row=test(i)
        if i in (7,9):
            print("OBSERVATION",i,"open RAM handles",row["openHandles"],"translation nodes",row["translatedHandles"],flush=True)
    mutation=True
    for i,old,new in [
        (2,'if(b->start==address&&b->owner==owner){','if(b->start==address&&b->owner==owner&&owner!=2){'),
        (2,'if(take)memcpy(span36','if(0)memcpy(span36'),
        (2,'return return36(p,3,old?old:UINT32_MAX);','return return36(p,3,0);'),
        (1,'return base+(address-b->start);','return base;'),
        (3,'if(r&&!release36(p,a[1],0))return 998;\n  break;\n case C36(VirtualAlloc):','if(!release36(p,a[1],0))return 998;\n  break;\n case C36(VirtualAlloc):'),
        (4,'if(!r){f_UnmapViewOfFile((void*)(uintptr_t)result.handle);last8(8);}','if(!r){last8(8);}'),
        (5,'if(!r){f_VirtualFree(memory,0,0x8000);last8(8);}','if(!r){last8(8);}'),
        (10,'if(block){','if(!block)release36(p,value,PROCESS);if(block){'),
        (9,'else if(op!=C36(GetStdHandle)&&op!=C36(GetCurrentProcess))f_CloseHandle(out);',''),
        (8,'if(arg!=HEAP)return 6;','if(arg!=HEAP)return 87;'),
    ]:
        if core.count(old)+inter.count(old)!=1:raise RuntimeError(('mutation occurrence',old))
        (d/'host.c').write_text(core.replace(old,new));(d/'interpreter.c').write_text(inter.replace(old,new))
        build()
        try:test(i)
        except ValueError as ex:print('Rejected compiled mutation',i,repr(old),str(ex),flush=True)
        else:raise RuntimeError(('mutation accepted',old))
    print("Host probes finished. Mode 7 observes lifetime only. No ISO or QEMU.")
