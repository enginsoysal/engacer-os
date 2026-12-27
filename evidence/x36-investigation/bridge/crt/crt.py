"""Independent CRT adapter tests. Run in source repository on Windows with Python and LLVM."""
from pathlib import Path
import tempfile,hashlib,subprocess,sys,random,json,zipfile,io
if not __debug__:raise RuntimeError('No -O')
w=Path(__file__).resolve().parent
commit='b6bd80f1b6341169b518027f083a7e147e4e8383'
def sha(f):return hashlib.sha256(f.read_bytes()).hexdigest()
def cut(s,a,b):
    i=s.index(a)
    return s[i:s.index(b,i)]
def run(args):subprocess.run(args,cwd=d,check=True,timeout=60)
def build():
    run(['clang','-D_CRT_SECURE_NO_WARNINGS','-O2','-Werror','-std=c17','-DENGINE_M14','-Iinclude','-Iuser/windows8','-Ithird_party/libx86emu','host.c',*objs,'-o','observe.exe'])
def test(i):
    cp=subprocess.run([str(d/'observe.exe'),str(i)+'.exe',str(i)],cwd=d,capture_output=True,text=True,timeout=10)
    if cp.returncode:raise RuntimeError((cp.returncode,cp.stderr))
    row=cp.stdout.strip().split()
    if len(row)!=9:raise RuntimeError(cp.stdout)
    keys='status exit live printed calls cdecl wrongStack steps'.split()
    v=dict(zip(keys,map(int,row[:-1])))
    v.update(lastImport=row[-1])
    if not mutation:print(i,v,flush=True)
    status={3:87,4:87,9:50,12:998,14:87}.get(i,0)
    expected=0 if status else 3 if i in (7,8) else seeds[i]+{1:((seeds[i]+7)&255),2:130,10:135}.get(i,0)
    if i in (11,13) and v['status']==87 and v['exit']==0:
        print('OBSERVED adjacent padded copy refused',i,flush=True)
        status=87;expected=0
    for key,value in dict(status=status,exit=expected,live=0,printed=int(i in (7,8)),wrongStack=0).items():
        if v[key]!=value:raise ValueError((key,value,v[key]))
    if not v['steps'] or not v['calls'] or v['cdecl']!=v['calls']-int(status!=0 or i in (6,7,8)):raise ValueError('incomplete')
print('commit',commit)
with tempfile.TemporaryDirectory() as tmp:
    d=Path(tmp)
    arc=subprocess.check_output(['git','archive','--format=zip',commit,'include','third_party/libx86emu',*['user/windows8/'+f for f in ('interpret36.c','interpret36.h','bridge36.c','bridge-crt36.inc','providers145.inc')]])
    with zipfile.ZipFile(io.BytesIO(arc)) as z:z.extractall(d)
    k=d/'user/windows8';emu=d/'third_party/libx86emu'
    for f in sorted([*k.iterdir(),*emu.glob('*.c'),*(emu/'include').glob('*.h'),d/'include/engine/base.h',d/'include/engine/winpe32_1410.h']):
        print(sha(f),f.relative_to(d).as_posix())
    s=(k/'bridge36.c').read_text()
    dispatch=cut(s,'static unsigned library36','typedef struct lock36')+cut(s,'#include "bridge-crt36.inc"',' if(!op){')+' return 50;\n}\n'
    core=(w/'host.c').read_text().replace('/* DISPATCH */',dispatch)
    (d/'host.c').write_text(core)
    objs=[]
    for f in sorted(emu.glob('*.c')):
        obj=f.stem+'.obj'
        run(['clang','-O2','-std=c17','-DDEBUG=0','-I',emu,'-c',f,'-o',obj])
        objs.append(obj)
    build()
    defs='malloc calloc realloc free memset memcpy memmove memcmp strlen wcslen strcmp wcscmp strstr wcsstr strncpy wcsncpy _exit abort _purecall stricmp'
    (d/'probe.def').write_text('LIBRARY msvcrt.dll\nEXPORTS\n'+'\n'.join(defs.split())+'\n')
    run(['llvm-dlltool','-m','i386','-d','probe.def','-l','probe.lib'])
    rng=random.Random(361103)
    seeds={}
    mutation=False
    for i in range(1,15):
        seeds[i]=rng.randrange(300,60000)
        run(['clang','-target','i686-pc-windows-msvc','-O1','-ffreestanding','-fno-builtin','-mno-sse','-mno-sse2','-fno-stack-protector','-Werror','-c',w/'guest.c','-DMODE='+str(i),'-DSEED='+str(seeds[i]),'-o','p.obj'])
        n=str(i)+'.exe'
        run(['lld-link','/entry:entry','/subsystem:console','/nodefaultlib','/timestamp:0','p.obj','probe.lib','/out:'+n])
        print(n,sha(d/n),'seed',seeds[i],flush=True)
        test(i)
