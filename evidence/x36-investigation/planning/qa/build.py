from pathlib import Path
import tempfile,hashlib,subprocess
w=Path(__file__).resolve().parent
root=Path.cwd()
src=root/'user/windows8'
def compile_probe(tmp,mutation=None):
    files=[src/'msi_db.c',src/'msi-plan147.c',src/'msi-cost147.c',root/'runtime/sha256.c']
    if mutation:
        old,new=mutation
        text=files[1].read_text()
        if text.count(old)!=1:raise ValueError(old)
        files[1]=tmp/'msi-plan147.c'
        files[1].write_text(text.replace(old,new))
    adapter=tmp/'run.c'
    adapter.write_text((w/'adapter.c').read_text(encoding="utf-8-sig")+'\n'+next(x for x in (src/'runtime.c').read_text().splitlines() if x.startswith('int case8('))+'\n')
    objects=[]
    for f in files+[adapter]:
        obj=tmp/(f.stem+'.obj')
        subprocess.run(['clang','--target=x86_64-pc-windows-msvc','-O2','-Wall','-Werror','-ffreestanding','-fno-builtin','-fno-stack-protector','-mno-stack-arg-probe','-I',root,'-I',root/'include','-I',src,'-c',f,'-o',obj],check=True)
        objects.append(obj)
    dll=tmp/'run.dll'
    subprocess.run(['lld-link','/dll','/noentry','/nodefaultlib','/timestamp:0','/out:'+str(dll),*objects],check=True)
    return dll
if __name__=='__main__':
    with tempfile.TemporaryDirectory() as d:compile_probe(Path(d))
