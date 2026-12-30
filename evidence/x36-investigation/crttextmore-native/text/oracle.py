import ctypes as C,json,struct
from pathlib import Path
w=Path(__file__).parent
a=C.CDLL('ucrtbase');P=C.c_void_p;H=C.c_uint64;I=C.c_int;W=C.c_ushort;U=C.c_uint
a.setlocale.restype=C.c_char_p
assert a.setlocale(0,b'C')==b'C'
a._errno.restype=C.POINTER(I)
a.towlower.argtypes=[W];a.towlower.restype=W
lower={i:n for i in range(65536) if (n:=a.towlower(i))!=i}
print('Windows lower mappings',len(lower))
h=C.CFUNCTYPE(None,P,P,P,C.c_uint,H)(lambda *x:None)
seth=a._set_thread_local_invalid_parameter_handler;seth.argtypes=[P];seth.restype=P;old=seth(h)
for fn in [a.wcsncmp,a._wcsnicmp]:fn.argtypes=[C.c_wchar_p,C.c_wchar_p,H]
a.wcstok_s.argtypes=[P,C.c_wchar_p,P];a.wcstok_s.restype=P
a.strcpy.argtypes=[P,C.c_char_p];a.strcpy.restype=P
a.ceilf.argtypes=[C.c_float];a.ceilf.restype=C.c_float
a.nan.restype=C.c_double;a.nanf.restype=C.c_float
rows=[];lines=[];ep=a._errno()
def wide(x):return 'L'+json.dumps(x).replace(r'\u0000',r'\000')
try:
 for l,r,k in [('Hello','hello',5),('HiA','hiZ',2),('a','aa',9),('ÄÅ','äå',2),('Ω','ω',1),('Ж','ж',1),('Ľ','ľ',1),('ẞ','ß',1),('Ａ','ａ',1),('','x',0),('a\0X','a\0B',4),('Θ','π',1),('文','a',2)]:
    lines.append(f'cmp({wide(l)},{wide(r)},{k});')
    for f in [a._wcsnicmp,a.wcsncmp]:
       ep[0]=0;v=f(l,r,k);rows.extend([1+(v>0)-(v<0),ep[0]])
 for raw in [b'',b'abc\0end',bytes([252,161,241]),b'abcdefghij']:
    buf=(C.c_ubyte*16)(*([165]*16));ep[0]=0
    rc=a.strcpy(C.byref(buf,2),raw)
    rows.extend([int(rc==C.addressof(buf)+2),ep[0],*buf])
    lines.append('cpy("'+''.join('\\%03o'%t for t in raw)+'");')
 for txt,sep in [('::α:β::C:',':'),('A,B;C',',;'),('abc',''),('','+'),(';;;',';')]:
    raw=(W*18)(*([0xa55a]*18));p=C.addressof(raw)+4;v=C.create_unicode_buffer(txt);C.memmove(p,v,C.sizeof(v));ctx=P(0)
    for i in range(5):
       ep[0]=0;rc=a.wcstok_s(p if not i else None,sep,C.byref(ctx))
       rows.extend([(rc-p)//2 if rc else 999,(ctx.value-p)//2 if ctx.value else 999,ep[0]])
    rows.extend(raw);lines.append('tok('+wide(txt)+','+wide(sep)+');')
 ep[0]=0;ctx=P(0);rows.extend([int(bool(a.wcstok_s(None,';',C.byref(ctx)))),ep[0]]);lines.append('invalid();')
 for n in [0,0x80000000,1,0x80000001,0xbf333333,0x3fc00000,0x4c000001,0x7f800000,0xff800000,0x7fcabcde]:
    ep[0]=0;v=a.ceilf(C.c_float.from_buffer_copy(struct.pack('<I',n)))
    rows.extend([struct.unpack('<I',struct.pack('<f',v))[0],ep[0]]);lines.append(f'ceiling({hex(n)}u);')
 for tag in [b'',b'1234',b'0x34',b'abc']:
    ep[0]=0;d=a.nan(tag);f=a.nanf(tag)
    rows.extend([*struct.unpack('<III',struct.pack('<df',d,f)),ep[0]]);lines.append(f'tagged("{tag.decode()}");')
finally:seth(old)
for n,z in [('expected.json',json.dumps([rows,lower])),('cases.inc','\n'.join(lines)+'\n')]:
 path=w/n
 if path.exists():assert path.read_text()==z
 else:path.write_text(z)
print(len(rows))
