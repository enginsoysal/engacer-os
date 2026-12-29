"""Capture the local Windows USER32 reference. No guest results are read here."""
from pathlib import Path
import ctypes as c,json,hashlib,sys
w=Path(__file__).parent
seed=(w/'challenge.bin').read_bytes()
assert len(seed)==128
dll=c.WinDLL('user32.dll')
fmt=c.CDLL('user32.dll')
def steps(s):
    data=c.create_string_buffer((s+'\0').encode('utf-16-le'))
    addr=c.addressof(data)
    for k in ('CharNextA','CharNextW','CharPrevW'):
        getattr(dll,k).restype=c.c_void_p
    def ptr(offset):return c.c_void_p(addr+2*offset)
    count=len(s.encode('utf-16-le'))//2
    return dict(next=[(dll.CharNextW(ptr(i))-addr)//2 for i in range(count+1)],prev=[(dll.CharPrevW(ptr(0),ptr(i))-addr)//2 for i in range(count+1)])
def sample(index):
    a,b,d,e,f,g,h=seed[index*8:index*8+7]
    n=-12345-a
    hexword=0xb08d0000|(b<<8)|d
    u=457+e
    small=0x5ab+f
    ch=65+g%26
    signed=-77-h
    formatstring='%s|%d|%08X|%06u|%04x|%%|%c|%i|%#x|%I64u|%.3s'
    result={}
    for wide in (False,True):
        dest=c.create_string_buffer(4096)
        to_ptr=lambda v:c.c_wchar_p(v) if wide else c.c_char_p(v.encode('ascii'))
        prefix='Åvé文' if wide else 'R&D'
        fn=fmt.wsprintfW if wide else fmt.wsprintfA
        ret=fn(dest,to_ptr(formatstring),to_ptr(prefix),n,c.c_uint(hexword),u,small,ch,signed,small,c.c_ulonglong(0x8123fedc00000000|hexword),to_ptr(prefix+"!"))
        result['wide' if wide else 'ansi']=dict(ret=ret,bytes=dest.raw[:(ret+1)*(2 if wide else 1)].hex())
    return result
raw=c.create_string_buffer(b'Ab Z')
p=c.addressof(raw)
dll.CharNextA.restype=c.c_void_p
result=dict(seed=hashlib.sha256(seed).hexdigest(),os=list(sys.getwindowsversion()[:3]),acp=c.windll.kernel32.GetACP(),ansi=[dll.CharNextA(c.c_void_p(p+i))-p for i in range(5)],wide=steps('A\u0301B\U0001F642Z'),tests=[sample(i) for i in range(2)])
print(json.dumps(result,ensure_ascii=True,indent=2))
if '--save' in sys.argv:
    with (w/'winref.json').open('x') as out:json.dump(result,out,indent=2)


