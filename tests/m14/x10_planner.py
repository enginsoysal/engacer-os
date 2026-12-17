"""Read-only table costing in isolation. No AppSearch, property actions or install."""
from pathlib import Path
import ctypes as c, hashlib, subprocess, sys, os
out=Path('build/x10')
out.mkdir(parents=True,exist_ok=True)
objects=[]
for src in ['tests/m14/x10_planner.c','user/windows8/msi_db.c','user/windows8/msi-plan147.c','user/windows8/msi-cost147.c','runtime/sha256.c','tests/m14/plan147_host.c']:
    obj=out/(Path(src).stem+'.obj')
    subprocess.run(['clang','--target=x86_64-pc-windows-msvc','-O2','-Wall','-Wextra','-Werror','-ffreestanding','-fno-builtin','-fno-stack-protector','-mno-stack-arg-probe','-Iinclude','-c',src,'-o',obj],check=True)
    objects.append(obj)
dll=out/'planner.dll'
subprocess.run(['lld-link','/dll','/noentry','/nodefaultlib','/out:'+str(dll),*objects],check=True)
lib=c.CDLL(str(dll.resolve()))
live={}
@c.CFUNCTYPE(c.c_void_p,c.c_void_p,c.c_size_t)
def alloc(_,n):
    b=c.create_string_buffer(n)
    live[c.addressof(b)]=b
    return c.addressof(b)
@c.CFUNCTYPE(None,c.c_void_p,c.c_void_p)
def free(_,p):
    del live[p]
@c.CFUNCTYPE(None,c.c_char_p)
def fail(msg):
    print(msg,flush=True)
    os._exit(2)
lib.init147(alloc,free,fail)
data=Path(sys.argv[1]).read_bytes()
sha=hashlib.sha256(data).hexdigest()
if sha!='0041a25845bc8c399b42d20f836616cb0b7020a8605348c089563bbc0c023356':
    raise ValueError('Expected original CMake 4.5.1 x64')
print(sha,flush=True)
print('actions',lib.open147(data,len(data)),flush=True)
lib.cost147(b'C:\Users\Owner')
print('files',lib.files147(),'selected',lib.selected147(),'bytes',lib.selected_bytes147())
ptr=c.c_void_p()
n=lib.cabinet(b'media1.cab',c.byref(ptr))
if not n or (lib.files147(),lib.selected147(),lib.selected_bytes147())!=(9115,9115,149795868):
    raise ValueError('Unexpected file selection or missing cabinet')
if n:
    (out/'original.cab').write_bytes(c.string_at(ptr,n))
    free(None,ptr.value)
lib.close147()
if live:raise RuntimeError('unreleased memory')

