from pathlib import Path
import ctypes as C,json,sys
w=Path(__file__).parent
b=(w/'challenge.bin').read_bytes()
v=int.from_bytes(b[:8],'little')
s=''.join(chr(65+n%26) for n in b[8:24])
samples=[
 (0,0,96,'%s: %d / %u / %#x / %c %%',[s,-2147483648,4294967295,v&0xffffffff,72]),
 (1,0,96,'%I64d|%lld|%llu',[-2**63,2**63-1,2**64-1]),
 (1,0,96,'%#08X|%#o|%#x|%+010d|% d',[0xabc,0o742,0,-948,321]),
 (0,0,96,'%hhd/%hhu/%hd/%hu/%lu/%ld',[254,257,32768,65537,0xffffffff,0x80000000]),
 (0,0,96,'%*.*s|%*.*s|%*.*s',[-19,7,s,14,0,s,8,-1,s]),
 (1,0,96,'%.0d:%.0u:%#.0o:%.7X:%+.0d',[0,0,0,0xc0ad,0]),
 (0,0,96,'%.3s-%*.*d-%*.*d-%-*c',[s,10,5,-12,-12,6,341,3,33]),
 (0,0,96,'%I64u:%zu:%td',[v,v,-91]),
 (1,0,96,'%p / %p',[0,0x10ac]),
 (0,0,96,'%c=%c/%c',[65,0,90]),
 (0,0,96,'%s|%07d|%-7d|%.0s',[0,-23,76,s]),
 (1,0,96,'|%9s|%-9.5s|%+6i|',['abc',s,52]),
 (0,0,5,'abcd',[]),(0,0,4,'abcd',[]),(0,0,3,'abcd',[]),
 (0,1,4,'abcd',[]),(0,1,3,'abcd',[]),
 (0,2,4,'abcd',[]),(0,2,3,'abcd',[]),
 (0,2,1,'%s',[s]),(0,2,0,'%s',[s]),
 (1,0,5,'abcd',[]),(1,0,4,'abcd',[]),(1,0,2,'abcd',[]),
 (1,0,3,'%s',[s]),(1,0,1,'',[]),
 (0,0,96,'%04X:%8.4d|%#.0x|%.3s',[0xba5e,17,0,s]),
]
api=C.CDLL('ucrtbase')
H=C.c_uint64
P=C.c_void_p
I=C.c_int
api._errno.restype=C.POINTER(I)
handler=C.CFUNCTYPE(None,P,P,P,C.c_uint,H)(lambda *x:None)
seth=api._set_thread_local_invalid_parameter_handler
seth.argtypes=[P];seth.restype=P
old=seth(handler)
lines=[]
out=[]
try:
 for n,(secure,flags,size,fmt,args) in enumerate(samples):
    fn=api.__stdio_common_vsprintf_s if secure else api.__stdio_common_vsprintf
    fn.argtypes=[H,P,H,C.c_char_p,P,P];fn.restype=I
    fixed=[C.create_string_buffer(k.encode()) if type(k)==str else k for k in args]
    va=(H*(len(args)+1))(*[k if type(k)==int else C.addressof(k) for k in fixed])
    buf=(C.c_ubyte*104)(*([165]*104))
    ep=api._errno()
    ep[0]=0
    rc=fn(flags,C.byref(buf,4),size,fmt.encode(),None,va)
    errno=ep[0]
    assert bytes(buf[:4])==b'\xa5'*4 and bytes(buf[4+size:])==b'\xa5'*(100-size)
    out.append(dict(i=n,secure=secure,flags=flags,size=size,format=fmt,result=rc,errno=errno,raw=bytes(buf).hex()))
    params=''.join(', '+(json.dumps(k) if type(k)==str else hex(k%(2**64))+'ULL') for k in args)
    lines.append(f'call({n}, {secure}, {flags}, {size}, {json.dumps(fmt)}{params});')
finally:seth(old)
for i,(secure,flags,cap,fmt,args) in enumerate([(0,0,24,'%f','1.5'),(1,0,24,'%ls','L"abc"'),(0,64,24,'%d','1'),(1,0,24,'%2147483648d','1'),(0,0,24,'%','0')],len(samples)):
 lines.append(f'call({i}, {secure}, {flags}, {cap}, {json.dumps(fmt)}, {args});')
for name,value in [('expected.json',json.dumps(out,indent=2)),('cases.inc','\n'.join(lines)+'\n')]:
 p=w/name
 if p.exists():assert p.read_text()==value
 else:p.write_text(value)
print(len(samples),[(x['i'],x['result'],x['errno']) for x in out[12:]])

