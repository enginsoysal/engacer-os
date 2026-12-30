from pathlib import Path
import contextlib,tempfile,ctypes as c,os,json,struct
w=Path(__file__).parent.resolve()
seed=(w/'challenge.bin').read_bytes()
assert len(seed)==128
u=c.CDLL('ucrtbase')
P,I,S,W=c.c_void_p,c.c_int,c.c_char_p,c.c_wchar_p
CB=c.CFUNCTYPE(None,P,P,P,c.c_uint,c.c_size_t)
@CB
def invalid(a,b,d,e,f): pass
def fn(n,ret,*args):
 f=getattr(u,n)
 f.argtypes=args;f.restype=ret
 return f
setinvalid=fn('_set_thread_local_invalid_parameter_handler',P,P)
old=setinvalid(invalid)
try:
 errno=fn('_errno',c.POINTER(I))()
 op=fn('_wopen',I,W,I)
 close=fn('_close',I,I)
 wr=fn('_write',I,I,S,I)
 acc=fn('_access',I,S,I)
 wacc=fn('_waccess',I,W,I)
 stream=fn('_fdopen',P,I,S)
 fileno=fn('_fileno',I,P)
 tell=fn('ftell',I,P)
 eof=fn('feof',I,P)
 read=fn('fgetc',I,P)
 finish=fn('fclose',I,P)
 def error(f,*args):
    errno[0]=0
    rc=f(*args)
    return [rc,errno[0]]
 with tempfile.TemporaryDirectory(dir=w) as t:
    with contextlib.chdir(t):
        k='restart.bin'
        out=error(op,k,0x8000)+error(acc,k.encode(),0)+error(wacc,k,4)
        fd=op(k,0x8301,384);assert fd>=3
        out+=[int(fd>=3),wr(fd,seed,23),wr(fd,seed[23:],105),close(fd)]
        out+=error(close,fd)
        out+=[acc(k.encode(),0),acc(k.encode(),4),wacc(k,0),wacc(k,4)]
        fd=op(k,0x8000);assert fd>=3
        f=stream(fd,b'rb');assert f
        out+=[int(fd>=3),int(bool(f)),int(fileno(f)==fd),tell(f),int(bool(eof(f)))]
        b=[read(f) for i in range(59)];middle=tell(f)
        b+=[read(f) for i in range(69)]
        out+=[b.count(-1),middle,tell(f),int(bool(eof(f))),read(f),int(bool(eof(f))),tell(f),finish(f)]
        out+=error(close,fd)
        assert Path(k).read_bytes()==seed==bytes(b)
finally:setinvalid(old)
assert len(out)==31
print(out)
p=w/'expected.json'
if not p.exists():p.write_text(json.dumps(out))
else:assert json.loads(p.read_bytes())==out

