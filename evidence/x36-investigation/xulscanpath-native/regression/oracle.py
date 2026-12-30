from pathlib import Path
w=Path(__file__).parent
import ctypes as C,json,struct
seed=(w/'challenge.bin').read_bytes()
samples=[
 (' -27 0011 0x2F','%d %i %i','iii'),
 ('1245','%2d%2u','ii'),
 ('777 1b 19','%o %x %u','iii'),
 ('-128 234 -1234','%hhd %hhu %hd','iii'),
 ('-1234567890123456 +7777777777','%lld %llu','ii'),
 ('x -71 9802!','x %*d %d!%n','ii'),
 ('32% done','%d%% %s','is'),
 ('\t Alpha21-Beta','%5s%d-%4s','sis'),
 ('abcd ef','%3c%c %c','sss'),
 ('abc123...','%[a-z]%[0-9]%n','ssi'),
 ('#abc-9!','%[^-]-%d%c','sis'),
 ('Q:#ABCDEF','%c:#%3[A-Z]%3[A-Z]','sss'),
 ('12 3.125 -8.5','%d %f %lf','iii'),
 ('-12.5e+02 0.125e-2','%le%lg','ii'),
 ('1.25x','%3lf%n','ii'),
 ('+42.75','%lf','i'),
 ('-0.0','%lf','i'),
 ('75 16.25 -1.5','%d %*f %f','ii'),
 ('48,no','%d,%d','ii'),
 ('bad','%d','i'),
 ('','%x','i'),
 ('\t  ','%d','i'),
 ('65324664','%u','i',4),
 ('123abcd','%d%s','is',3),
 ('hello','%s','s',0),
 ('c42','%*c%d','i'),
 ('+'.join(str(n) for n in seed[:3]),'%u+%u+%u','iii'),
 (''.join(chr(65+n%26) for n in seed[5:16]),'%5[A-Z]%3c%n','ssi'),
 ('  -789.5','%lf%n','ii',6),
 ('4x','%i%c','is'),
 ('8\t   ABCzzz','%d %3[A-Z]%s','iss'),
 ('ab12x','%*2c%2d%n','ii')
]
P=C.c_void_p;H=C.c_uint64;I=C.c_int
u=C.CDLL('ucrtbase');u.setlocale.restype=C.c_char_p
assert u.setlocale(0,b'C')==b'C'
fn=u.__stdio_common_vsscanf;fn.argtypes=[H,C.c_char_p,H,C.c_char_p,P,P];fn.restype=I
u._errno.restype=C.POINTER(I);ep=u._errno()
h=C.CFUNCTYPE(None,P,P,P,C.c_uint,H)(lambda *x:None)
seth=u._set_thread_local_invalid_parameter_handler;seth.argtypes=[P];seth.restype=P;old=seth(h)
rows=[];cases=[]
try:
 for opt in [0,1]:
    extra=[('abcdef','%s','s',-1,4),('ABCDEFG','%[A-Z]','s',-1,3),('abc','%3c','s',-1,2)] if opt else []
    for src,fmt,kinds,*limits in samples+extra:
        limit=limits[0] if limits else -1
        cap=limits[1] if len(limits)>1 else 16
        b=(C.c_ubyte*96)(*([165]*96));params=[];text=[]
        for i,k in enumerate(kinds):
            params.append(C.addressof(b)+8+i*24);text.append('P(%d)'%i)
            if opt and k=='s':params.append(cap);text.append(str(cap))
        arg=(H*len(params))(*params);ep[0]=0
        result=fn(opt,src.encode(),limit,fmt.encode(),None,arg)
        rows.append([result,ep[0],bytes(b).hex()])
        cases.append(' test(%d,%s,(H)%d,%s,%s);'%(opt,json.dumps(src),limit,json.dumps(fmt),','.join(text)))
finally:seth(old)
p=w/'expected.json';q=w/'cases.h'
if p.exists():assert rows==json.loads(p.read_bytes()) and q.read_text().splitlines()==cases
else:p.write_text(json.dumps(rows,indent=2));q.write_text('\n'.join(cases)+'\n')
print(len(rows),'Windows UCRT ordinary and secure calls')
