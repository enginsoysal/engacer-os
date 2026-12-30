import ctypes as C,json,unicodedata
from pathlib import Path
w=Path(__file__).parent
a=C.CDLL('ucrtbase');P=C.c_void_p;H=C.c_uint64;I=C.c_int;W=C.c_ushort;U=C.c_uint
a.setlocale.restype=C.c_char_p
assert a.setlocale(0,b'C')==b'C'
a._errno.restype=C.POINTER(I)
h=C.CFUNCTYPE(None,P,P,P,C.c_uint,H)(lambda *x:None)
seth=a._set_thread_local_invalid_parameter_handler;seth.argtypes=[P];seth.restype=P;old=seth(h)
a.wcstoul.argtypes=[P,P,I];a.wcstoul.restype=U
rows=[];lines=[];ep=a._errno()
pairs=[('0x',16),('0xf!x',0),('  -0X1abx',16),('0xzzz',0),('4294967295!',10),('4294967296x',0),('-4294967295x',10),('-4294967296x',10),('-21',10),('0777!',0),('08',0),('aBz',36),('abc',1),('123',37),('123',-1),('bad',0),('9'*180+'z',10),('１٢3x',10),('０xFF',0),('１２Ａ',16),('',0),('\t+ 1',10),('aB',10),('İ1',10)]
for i in range(128,65536):
 if unicodedata.decimal(chr(i),-1)==0:pairs.append((chr(i+1)+chr(i+8)+'a',10))
try:
 for s,k in pairs:
    x=C.create_unicode_buffer(s);end=P(123)
    ep[0]=0;v=a.wcstoul(x,C.byref(end),k)
    rows.extend([v,(end.value-C.addressof(x))//2 if end.value not in (123,None) else (0xffffffff if not end.value else 0xfffffffe),ep[0]])
    lines.append(f'parse(L{json.dumps(s)},{k});')
finally:seth(old)
for n,z in [('expected.json',json.dumps(rows)),('cases.inc','\n'.join(lines)+'\n')]:
 path=w/n
 if path.exists():assert path.read_text()==z
 else:path.write_text(z)
print(len(pairs),[hex(ord(x[0])-1) for i,(x,k) in enumerate(pairs) if i>=24 and rows[3*i]==18])

