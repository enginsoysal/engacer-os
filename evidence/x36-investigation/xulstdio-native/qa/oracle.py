from pathlib import Path
w=Path(__file__).parent
import ctypes as c,json,tempfile
u=c.CDLL('ucrtbase');P,I,S,W,T,H=c.c_void_p,c.c_int,c.c_char_p,c.c_wchar_p,c.c_longlong,c.c_size_t
def fn(n,ret,*args):
 f=getattr(u,n)
 f.argtypes=args;f.restype=ret
 return f
assert fn('setlocale',S,I,S)(0,b'C')==b'C'
e=fn('_errno',c.POINTER(I))()
h=c.CFUNCTYPE(None,P,P,P,c.c_uint,H)(lambda *x:None)
seth=fn('_set_thread_local_invalid_parameter_handler',P,P)
old=seth(h)
op=fn('_wfopen',P,W,W)
fileno=fn('_fileno',I,P)
close=fn('fclose',I,P)
rd=fn('fgetc',I,P)
wr=fn('fputc',I,I,P)
eof=fn('feof',I,P)
err=fn('ferror',I,P)
rewind=fn('rewind',None,P)
tell=fn('ftell',I,P)
isatty=fn('_isatty',I,I)
mk=fn('_mktemp_s',I,P,H)
wmk=fn('_wmktemp_s',I,P,H)
seed=(w/'challenge.bin').read_bytes()
row=[]
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'data';p.write_bytes(seed)
 f=op(str(p),'rb');assert f
 fd=fileno(f)
 row.extend([isatty(fd),int(bool(err(f))),int(bool(eof(f))),rd(f),tell(f)])
 for _ in range(127):rd(f)
 row.extend([tell(f),int(bool(eof(f))),rd(f),int(bool(eof(f))),int(bool(err(f)))])
 rewind(f)
 row.extend([tell(f),int(bool(eof(f))),int(bool(err(f))),rd(f)])
 assert close(f)==0;f=op(str(p),'rb');assert f
 row.extend([wr(75,f),int(bool(err(f)))])
 rewind(f)
 row.extend([tell(f),int(bool(eof(f))),int(bool(err(f))),rd(f),close(f)])
 e[0]=919;row.extend([isatty(fd),e[0],isatty(-1),e[0]])
 for wide,func in [(False,mk),(True,wmk)]:
    make=c.create_unicode_buffer if wide else c.create_string_buffer
    def new(path):return make(path if wide else path.encode('ascii'),512)
    name=str(Path(d)/'controlXXXXXX')
    buf=new(name)
    row.append(func(buf,512));first=buf.value
    p=Path(first if wide else first.decode('ascii'))
    row.extend([len(first)==len(name),not p.exists()]);p.write_bytes(seed)
    buf=new(name);row.append(func(buf,512))
    row.extend([buf.value!=first,not Path(buf.value if wide else buf.value.decode('ascii')).exists()])
    for text,cap in [('X',512),('WrongXXXX',512),('smallXXXXXX',5)]:
        buf=new(text);e[0]=0
        row.extend([func(buf,cap),e[0],not buf.value])
seth(old)
p=w/'expected.json'
if p.exists():assert row==json.loads(p.read_bytes())
else:p.write_text(json.dumps(row))
print(len(row),row)


import subprocess,sys
pipe=subprocess.check_output([sys.executable,'-c',"import ctypes as c;u=c.CDLL('ucrtbase');u._setmode(1,0x4000);u.putchar(126);u.puts(b'XUL-pipe');u.fflush(None)"])
assert pipe==b'~XUL-pipe\r\n'
