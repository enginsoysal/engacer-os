import ctypes,hashlib,subprocess,struct,json,tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
ROOT=Path.cwd()
out=ROOT/'build/x10'
tools={'clang':'clang','lld-link':'lld-link'}
command=lambda args:subprocess.run(args,check=True)
objects=[]
for source in ['user/windows8/cab147.c','third_party/libmspack/lzxd.c','third_party/miniz/miniz_tinfl.c','tests/m14/cab147_host.c']:
    obj=out/(Path(source).stem+'.obj')
    command([tools['clang'],'--target=x86_64-pc-windows-msvc','-O2','-std=c17','-ffreestanding','-fno-builtin','-fno-stack-protector','-mno-stack-arg-probe','-Wall','-Wextra','-Werror','-DMSPACK_NO_DEFAULT_SYSTEM','-DSIZEOF_OFF_T=8','-DDEBUG=0','-I',ROOT/'third_party/libmspack-port','-I',ROOT/'third_party/libmspack','-I',ROOT/'third_party/miniz-port','-I',ROOT/'third_party/miniz','-include',ROOT/'third_party/miniz-port/config74.h','-I',ROOT/'include','-I',ROOT/'user/windows8','-c',ROOT/source,'-o',obj]);objects.append(obj)
dll=out/'cab147.dll';command([tools['lld-link'],'/dll','/noentry','/nodefaultlib','/timestamp:0','/out:'+str(dll),*objects]);lib=ctypes.CDLL(str(dll))
alloc_type=ctypes.CFUNCTYPE(ctypes.c_void_p,ctypes.c_void_p,ctypes.c_size_t);free_type=ctypes.CFUNCTYPE(None,ctypes.c_void_p,ctypes.c_void_p)

live={}
@alloc_type
def allocate(_,n):
    buf=ctypes.create_string_buffer(n)
    live[ctypes.addressof(buf)]=buf
    return ctypes.addressof(buf)
@free_type
def release(_,ptr):
    if ptr:del live[ptr]
lib.init147(allocate,release)
data=(out/'original.cab').read_bytes()
def require(value,detail):
    if not value:raise ValueError(detail)

def check_open(blob):
    return lib.open_stream147(blob,len(blob))
require(hashlib.sha256(data).hexdigest()=='d4d05141aab9a99ab5c1fc63e2a10364c6e117d41fe808eb6c50b9ecd797c262',"cabinet identity")
negative=[]
for label,offset,value in [('folder overflow',struct.unpack_from('<I',data,16)[0]+8,b'\xff\xff'),
                           ('overlapping folders',44,data[36:40]),
                           ('corrupt block',len(data)-1,bytes([data[-1]^1]))]:
    changed=data[:offset]+value+data[offset+len(value):]
    require(check_open(changed)==1,label)
    require(not live,'leak on refusal')
    negative.append(label)
require(check_open(data)==0,'open')
require(lib.count147()==9115 and lib.bytes147()==149795868,'metadata')
files={}
@ctypes.CFUNCTYPE(ctypes.c_int,ctypes.c_void_p,ctypes.POINTER(ctypes.c_char_p),ctypes.c_uint,ctypes.c_void_p,ctypes.c_uint)
def sink(_,f,o,b,n):
    name=f[0].decode()
    entry=files.setdefault(name,[hashlib.sha256(),0])
    if o!=entry[1]:return 1
    entry[0].update(ctypes.string_at(b,n))
    entry[1]+=n
    return 0
require(lib.walk147(sink,None)==0,'decode')
lib.close147()
if live:raise ValueError(len(live))
if len(files)!=9115:raise ValueError('count')
with tempfile.TemporaryDirectory(dir=out) as tmp:
    subprocess.run(['expand.exe','-F:*',str(out/'original.cab'),tmp],check=True,stdout=subprocess.DEVNULL)
    reference=Path(tmp)
    # Win32 expand strips terminal periods from CAB keys on disk.
    disk_names={key.rstrip('.') for key in files}
    require(len(disk_names)==len(files),'non-unique reference names')
    require({p.name for p in reference.iterdir()}==disk_names,'file list')
    def compare(name):
        h,n=files[name]
        ref=(reference/name.rstrip(".")).read_bytes()
        require(len(ref)==n and h.digest()==hashlib.sha256(ref).digest(),name)
        return h.hexdigest()
    with ThreadPoolExecutor(max_workers=8) as pool:
        hashes=dict(zip(sorted(files),pool.map(compare,sorted(files))))
report=dict(cabinet=hashlib.sha256(data).hexdigest(),negative=negative,files=len(files),
            bytes=sum(v[1] for v in files.values()),reference='Windows expand.exe',sha256=hashes)
(out/'compare.json').write_text(json.dumps(report,indent=2)+'\n')
print({k:v for k,v in report.items() if k!='sha256'})
