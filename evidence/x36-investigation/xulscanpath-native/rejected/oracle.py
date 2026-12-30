from pathlib import Path
w=Path(__file__).parent
import ctypes as C,json,struct
seed=(w/'challenge.bin').read_bytes()
samples=[
 (' -27 0011 0x2F','%d %i %i',3),
 ('1245','%2d%2u',2),
 ('777 1b 19','%o %x %u',3),
 ('-128 234 -1234','%hhd %hhu %hd',3),
 ('-1234567890123456 +7777777777','%lld %llu',2),
 ('x -71 9802!','x %*d %d!%n',2),
 ('32% done','%d%% %s',2),
 ('\t Alpha21-Beta','%5s%d-%4s',3),
 ('abcd ef','%3c%c %c',3),
 ('abc123...','%[a-z]%[0-9]%n',3),
 ('#abc-9!','%[^-]-%d%c',3),
 ('Q:#ABCDEF','%c:#%3[A-Z]%3[A-Z]',3),
 ('12 3.125 -8.5','%d %f %lf',3),
 ('-12.5e+02 0.125e-2','%le%lg',2),
 ('1.25x','%3lf%n',2),
 ('+42.75','%lf',1),
 ('-0.0','%lf',1),
 ('75 16.25 -1.5','%d %*f %f',2),
 ('48,no','%d,%d',2),
 ('bad','%d',1),
 ('','%x',1),
 ('\t  ','%d',1),
 ('65324664','%u',1,4),
 ('123abcd','%d%s',2,3),
 ('hello','%s',1,0),
 ('+'.join(str(n) for n in seed[:3]),'%u+%u+%u',3),
 ('  -789.5','%lf%n',2,6),
 ('ΔΩ 12','%ls%d',2),
 ('ΔΩ 12','%lc%lc%n',3),
 ('Ωabc9','Ω%ls',1,4),
 ('Été-42','%l[^-]-%u',2),
 ('ΩΣΔ123','%l[ΩΣΔ]%d',2),
 ('𐐷T ab','%ls%n',2),
 ('𐐷T ab','%ls%n',2,2),
 ('é X','%lc %hs',2),
 ('Alpha Z','%S %C',2),
 ('0x2D|abc','%i|%3lc',2,7),
 ('1234.125','%lf',1,4)]
P=C.c_void_p;H=C.c_uint64;I=C.c_int
u=C.CDLL('ucrtbase');u.setlocale.restype=C.c_char_p
assert u.setlocale(0,b'C')==b'C'
fn=u.__stdio_common_vswscanf;fn.argtypes=[H,C.c_wchar_p,H,C.c_wchar_p,P,P];fn.restype=I
u._errno.restype=C.POINTER(I);ep=u._errno()
h=C.CFUNCTYPE(None,P,P,P,C.c_uint,H)(lambda *x:None)
seth=u._set_thread_local_invalid_parameter_handler;seth.argtypes=[P];seth.restype=P;old=seth(h)
rows=[];cases=[]
def literal(s):return 'L'+json.dumps(s,ensure_ascii=False)
try:
 for opt in [0,2]:
    for src,fmt,n,*limits in samples:
        limit=limits[0] if limits else -1
        b=(C.c_ubyte*96)(*([165]*96))
        arg=(H*n)(*[C.addressof(b)+8+i*24 for i in range(n)]);ep[0]=0
        result=fn(opt,src,limit,fmt,None,arg)
        rows.append([result,ep[0],bytes(b).hex()])
        cases.append(' test(%d,%s,(H)%d,%s,%s);'%(opt,literal(src),limit,literal(fmt),','.join('P(%d)'%i for i in range(n))))
finally:seth(old)
canon=C.WinDLL('api-ms-win-core-path-l1-1-0.dll').PathCchCanonicalize
canon.argtypes=[P,H,C.c_wchar_p];canon.restype=I
paths=['','.','..','\\','..\\..','a\\..\\b','a\\b\\..\\c','a\\.\\b\\','..\\unseen\\..\\x','\\x\\..\\a','C:','C:\\','D:folder\\..\\file','C:\\x\\..\\..\\abc','C:\\a\\.\\b\\..\\z','C:\\a\\\\b','C:\\a.\\b...','C:/a/../b','\\\\server\\share\\a\\..\\z','\\\\server\\share\\..\\z','\\\\server\\share\\..\\..\\z','\\\\server\\share\\folder\\.\\','C:\\Ω\\δ\\..\\𐐷','C:\\..\\x','..\\Files\\'+seed[:4].hex()]
for src,cap in [(p,40) for p in paths]+[('C:\\a\\..\\z',i) for i in (0,1,2,3,4,5,6,9)]+[('foo',2),('foo',4),('C:',3),('C:',4)]:
    b=(C.c_ubyte*96)(*([165]*96))
    rc=canon(C.byref(b,8),cap,src)
    rows.append([rc,0,bytes(b).hex()])
    cases.append(' path(%d,%s);'%(cap,literal(src)))
p=w/'expected.json';q=w/'cases.h'
if p.exists():assert rows==json.loads(p.read_bytes()) and q.read_text(encoding='utf-8').splitlines()==cases
else:p.write_text(json.dumps(rows,indent=2));q.write_text('\n'.join(cases)+'\n',encoding='utf-8')
print(2*len(samples),len(rows)-2*len(samples),len(rows),'Windows calls')

