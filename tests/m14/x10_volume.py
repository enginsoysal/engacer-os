"""Host fault injection on an independently encoded, populated v3 catalog."""
import ctypes as c
import json
import secrets
import struct
import zlib
from fixture1 import library, types

lib=library(['stream_seal11','stream_check11','collect','publish','discard','move_files'])
blocks=4096
disk=bytearray(blocks*4096)
base=c.addressof((c.c_char*len(disk)).from_buffer(disk))
fault=None

def check(ok,what):
    if not ok: raise AssertionError(what)

@types.IO
def read(_,block,buf,n):
    if block>=blocks or n!=4096:return 1
    c.memmove(buf,base+block*4096,n)
    return 0

@types.IO
def write(_,block,buf,n):
    if block>=blocks or n!=4096 or block==fault:return 1
    c.memmove(base+block*4096,buf,n)
    return 0

@types.FLUSH
def flush(_):return 0

@types.SOURCE
def source(_,off,buf,n):
    if off+n>len(payload):return 1
    c.memmove(buf,payload[off:off+n],n)
    return 0

def mount():
    v=types.Volume(read=read,write=write,flush=flush,blocks=blocks)
    check(lib.v6_mount(c.byref(v))==0,'mount')
    return v

def fetch(v):
    buf=c.create_string_buffer(256)
    n=c.c_uint()
    check(lib.v6_read(c.byref(v),key,0,buf,len(buf),c.byref(n))==0,'read')
    return buf.raw[:n.value]

slots=12288
count=9115
for i in range(count):
    struct.pack_into('<256sQQII',disk,4096+i*280,('/file%d'%i).encode(),0,0,0,1)
struct.pack_into('<8sIIQQII',disk,0,b'ENGINEV6',3,280,blocks,1,slots,zlib.crc32(disk[4096:4096+slots*280]))
struct.pack_into('<I',disk,4092,zlib.crc32(disk[:4092]))
v=mount()
key=b'/new'
original=payload=secrets.token_bytes(128)
check(lib.v6_put(c.byref(v),key,len(payload),source,None)==0,'insert')
check(v.entries[count].path==key,'slot')
payload=secrets.token_bytes(128)
failures=[1,420,840,0]
for fault in failures:
    v=mount()
    check(lib.v6_put(c.byref(v),key,len(payload),source,None)==1,'injected error')
    check(fetch(mount())==original,'lost original')
fault=None
v=mount()
check(lib.v6_put(c.byref(v),key,len(payload),source,None)==0,'replacement')
check(fetch(mount())==payload,'lost replacement')
disk[4096+count*280]^=1
check(fetch(mount())==original,'failed CRC fallback')
print(json.dumps(dict(scope='host volume with synthetic initial table',initial=count,inserted_slot=count,
                      failed_blocks=failures,remount=True,corruption_fallback=True)))

class Move(c.Structure):
    _fields_=[('source',c.c_char*256),('target',c.c_char*256)]
def stage(v,i):
    data=bytes([i])*65
    check(not lib.v6_stream_begin(c.byref(v),('/stage%d'%i).encode(),len(data)),'begin')
    check(not lib.v6_stream_append(c.byref(v),data,len(data)),'append')
    check(not lib.v6_stream_seal11(c.byref(v)),'seal')
    done=c.c_uint()
    while not done.value:
        check(not lib.v6_stream_check11(c.byref(v),c.byref(done)),'verify')
    return lib.v6_collect(c.byref(v))

v=mount()
for i in range(127):check(not stage(v,i),'collect')
check(not mount().entries[count+1].kind,'early publication')
check(not stage(v,127),'publish full group')
v=mount()
moves=(Move*128)()
for i,m in enumerate(moves):
    m.source=('/stage%d'%i).encode()
    m.target=('/target%d'%i).encode()
moves[127].target=moves[0].target
check(lib.v6_move_files(c.byref(v),moves,128)==4,'duplicate destination accepted')
check(mount().entries[count+1].path==b'/stage0','partial rename')
moves[127].target=b'/target127'
check(not lib.v6_move_files(c.byref(v),moves,128),'rename')
v=mount()
for i,m in enumerate(moves):
    key=m.target
    check(fetch(v)==bytes([i])*65,'group contents')
check(not stage(v,0),'last group')
fault=(1-v.active)*841
check(lib.v6_publish(c.byref(v))==1,'failed header')
lib.v6_discard(c.byref(v))
fault=None
v=mount()
check(not v.entries[count+129].kind,'failed group appeared')
check(not stage(v,1) and not lib.v6_publish(c.byref(v)),'last group publish')
key=b'/stage1'
check(fetch(mount())==bytes([1])*65,'last group bytes')
print('128 staged and promoted, duplicate and failed header refused, final partial group persisted')
