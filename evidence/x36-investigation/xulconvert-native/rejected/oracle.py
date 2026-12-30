from pathlib import Path
w=Path(__file__).parent
import ctypes as c,json,struct
seed=(w/'challenge.bin').read_bytes()
u=c.CDLL('ucrtbase');u.setlocale.restype=c.c_char_p
assert u.setlocale(0,b'C')==b'C'
U,H,P,I,L,S,W,D=c.c_uint,c.c_ulonglong,c.c_void_p,c.c_int,c.c_longlong,c.c_char_p,c.c_wchar_p,c.c_double
class Div(c.Structure):_fields_=[('q',I),('r',I)]
class Div64(c.Structure):_fields_=[('q',L),('r',L)]
def decl(n,r,*ts):
 f=getattr(u,n);f.argtypes=list(ts);f.restype=r;return f
a64=decl('_i64toa',P,L,P,I);b64=decl('_ui64toa',P,H,P,I)
wtoi=decl('_wtoi',I,W);atof=decl('atof',D,S);mbs=decl('mbsrtowcs',H,P,P,H,P)
dec=decl('strtoll',L,S,P,I);pos=decl('strtoull',H,S,P,I);wide=decl('wcstol',I,W,P,I)
cmp=decl('_strnicmp',I,S,S,H);wcmp=decl('_wcsicmp',I,W,W);lwr=decl('_wcslwr',P,P)
cprint=decl('isprint',I,I);wd=decl('iswdigit',I,c.c_ushort);up=decl('towupper',c.c_ushort,c.c_ushort)
ncpy=decl('strncpy_s',I,P,H,S,H)
div=decl('div',Div,I,I);imax=decl('imaxdiv',Div64,L,L);lld=decl('lldiv',Div64,L,L)
u._errno.restype=c.POINTER(I);ep=u._errno()
h=c.CFUNCTYPE(None,P,P,P,U,H)(lambda *x:None)
seth=decl('_set_thread_local_invalid_parameter_handler',P,P);old=seth(h)
names=[];data=[];rows=[]
def push(n,*xs):
 names.append([n,len(data)])
 data.extend(x&0xffffffffffffffff for x in xs)
def guard():return (c.c_ubyte*80)(*([165]*80))
def words(b):return struct.unpack('<10Q',bytes(b))
def sign(v):return (v>0)-(v<0)
def lit(s):return json.dumps(s)
for i in [*range(256),0x3c3,0xff19,0x0661,0x0416,0xffff]:
 rows.append(f' cls({i});')
 push('ctype',cprint(i) if i<256 else 0,wd(i),up(i))
for num in [0,1,-1,2**63-1,-2**63,0x1122334455667788,-0x7fffffff,int.from_bytes(seed[:8],'little')]:
 for base in [2,8,10,16,36]:
    rows.append(' istr(0x%xULL,%d);'%(H(num).value,base))
    for fn in (a64,b64):
        v=guard();p=c.addressof(v)+4;ep[0]=0
        result=fn(num,p,base)
        push('itoa',int(p==result),ep[0],*words(v))
texts=['0','-0','100','+042','-4097','0x','-0x1fZ','+143.25e+02','  122a ','1.25e-300','1e+400','-1e-500','-9.4','-2147483648','2147483647','2147483648','-2147483649','-9223372036854775808','-9223372036854775809','9223372036854775807','9223372036854775808','18446744073709551615','18446744073709551616','-18446744073709551615','-18446744073709551616','bad','','   -','ffff0042z','0xFFFFFFFFFFFFFFFF','09','1234!']
for text in texts:
 t=text.encode()
 for base in (0,10,16):
    rows.append(' parse(%s,L%s,%d);'%(lit(text),lit(text),base))
    for fn,src,scale in [(dec,c.create_string_buffer(t),1),(pos,c.create_string_buffer(t),1),(wide,c.create_unicode_buffer(text),2)]:
        end=P();ep[0]=0;r=fn(src,c.byref(end),base)
        push(fn.__name__,r,(end.value-c.addressof(src))//scale,ep[0])
 ep[0]=0;r=wtoi(text);push('wtoi',r,ep[0])
 ep[0]=0;v=atof(t);push('atof',struct.unpack('<Q',struct.pack('<d',v))[0],ep[0])
 rows.append(' plain(%s,L%s);'%(lit(text),lit(text)))
for raw in [b'',b'Alpha',b'Qz08',b'a\x80c',b'\xc3\xa9']:
 for limit in [0,1,3,7,30]:
    for query in [False,True]:
        b=guard();s=c.create_string_buffer(raw);p=P(c.addressof(s));state=H()
        ep[0]=0;result=mbs(None if query else c.addressof(b)+8,c.byref(p),limit,c.byref(state))
        offset=p.value-c.addressof(s) if p.value is not None else -1
        push('mbsrtowcs',result,offset,ep[0],state.value,*words(b))
        rows.append(' mbs("'+''.join('\\%03o'%k for k in raw)+'",'+str(limit)+','+str(int(query))+');')
for a,b in [('Alice','aLICE'),('A0','a1'),('Abcd','AB'),('a','aBc'),('É','é'),('ÄaB','Äab'),('Z','z'),('','test')]:
 for count in (0,1,3,8):
    rows.append(' cmp(%s,%s,L%s,L%s,%d);'%(lit(a.encode('latin1').decode('latin1')) if a.isascii() else '"\\%03o%s"'%(ord(a[0]),a[1:]),lit(b) if b.isascii() else '"\\%03o%s"'%(ord(b[0]),b[1:]),lit(a),lit(b),count))
    v=guard();p=c.addressof(v)+4;buf=(a+'\0').encode('utf-16le');c.memmove(p,buf,len(buf))
    push('string',sign(cmp(a.encode('latin1'),b.encode('latin1'),count)),sign(wcmp(a,b)),int(lwr(p)==p),*words(v))
for count in [0,3,-1,7,15]:
 for cap in [1,4,8,10]:
    rows.append(' cp(%d,(H)%d);'%(cap,count))
    v=guard();ep[0]=0;rc=ncpy(c.addressof(v)+4,cap,b'Example',count)
    push('strncpy_s',rc,ep[0],*words(v))
for a,b in [(0,2),(39,7),(-39,7),(39,-7),(-39,-7),(2**31-1,-2),(-2**31,7),(2**63-1,123),(-2**63,1993),(-112233445566778,508)]:
 rows.append(' qr((long long)0x%xULL,%d);'%(H(a).value,b))
 for fn in [div,imax,lld]:
    q=fn(a,b);push(fn.__name__,q.q,q.r)
seth(old)
p=w/'expected.json';q=w/'cases.h'
if p.exists():assert [names,data]==json.loads(p.read_bytes()) and q.read_text().splitlines()==rows
else:p.write_text(json.dumps([names,data]));q.write_text('\n'.join(rows)+'\n')
print('Windows C-locale rows',len(names),'words',len(data))
assert len(data)<8192

