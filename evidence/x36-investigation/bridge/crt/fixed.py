"""Independent CRT adapter tests. Run in source repository on Windows with Python and LLVM."""
from pathlib import Path
import tempfile,hashlib,subprocess,sys,random,json,zipfile,io
if not __debug__:raise RuntimeError('No -O')
w=Path(__file__).resolve().parent
commit='eefbff9fcc9deb4dc6d516da60abc782521c276e'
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
    status={3:87,4:87,9:50,12:998,14:87,15:87,16:87,17:87,18:87}.get(i,0)
    expected=0 if status else 3 if i in (7,8) else seeds[i]+{1:((seeds[i]+7)&255),2:130,10:135}.get(i,0)
    for key,value in dict(wrongStack=0,status=status,exit=expected,live=0,printed=int(i in (7,8))).items():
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
    for i in range(1,20):
        seeds[i]=rng.randrange(300,60000)
        run(['clang','-target','i686-pc-windows-msvc','-O1','-ffreestanding','-fno-builtin','-mno-sse','-mno-sse2','-fno-stack-protector','-Werror','-c',w/'fixed.c','-DMODE='+str(i),'-DSEED='+str(seeds[i]),'-o','p.obj'])
        n=str(i)+'.exe'
        run(['lld-link','/entry:entry','/subsystem:console','/nodefaultlib','/timestamp:0','p.obj','probe.lib','/out:'+n])
        print(n,sha(d/n),'seed',seeds[i],flush=True)
        test(i)

    mutation=True
    path=k/'bridge-crt36.inc'
    orig=path.read_text()
    for i,old,new in [
        (11,'a>b?a-b<read_units*width:b-a<n*width','(a>b?a-b:b-a)<n*width'),
        (15,'a-b<read_units*width','a-b<y*width'),
        (2,'if(n>y)memset','if(0)memset'),
        (1,'return return36(p,0,res);','return return36(p,1,res);'),
        (1,'if(op==3)memset(dst,(int)b,n);','if(op==3)memset(dst,0,n);'),
        (1,'if(a!=b)memcpy(dst,src,n);','if(a!=b)memcpy(dst,src,n-1);'),
        (10,'if(a&&(res||!b))release36','if(a)release36'),
        (7,'terminate36(p,3);','terminate36(p,0);'),
    ]:
        if orig.count(old)!=1:raise RuntimeError(('mutation occurrence',old))
        path.write_text(orig.replace(old,new))
        build()
        try:test(i)
        except ValueError as ex:print('Rejected compiled mutation',i,repr(old),str(ex),flush=True)
        else:raise RuntimeError(('mutation accepted',old))
    print("Fixed CRT trials and temporary mutations complete.")
