from pathlib import Path
w=Path(__file__).parent
import ctypes as c,json,tempfile,os
u=c.CDLL('ucrtbase');u.setlocale.restype=c.c_char_p
assert u.setlocale(0,b'C')==b'C'
U,H,P,I,L,S,W=c.c_uint,c.c_ulonglong,c.c_void_p,c.c_int,c.c_longlong,c.c_char_p,c.c_wchar_p
def decl(n,r,*ts):
 f=getattr(u,n);f.argtypes=list(ts);f.restype=r;return f
o=decl('_wopen',I,W,I,I);close=decl('_close',I,I);write=decl('_write',I,I,P,U)
stat=decl('_wstat64',I,W,P);fstat=decl('_fstat64i32',I,I,P);chmod=decl('_wchmod',I,W,I)
mkdir=decl('_mkdir',I,S);rm=decl('remove',I,S);rmdir=decl('_wrmdir',I,W)
cwd=decl('_wgetdcwd',P,I,P,I);full=decl('_fullpath',P,P,S,H);free=decl('free',None,P)
put=decl('_putenv_s',I,S,S);get=decl('getenv_s',I,P,P,H,S)
u._errno.restype=c.POINTER(I);ep=u._errno()
h=c.CFUNCTYPE(None,P,P,P,U,H)(lambda *x:None)
seth=decl('_set_thread_local_invalid_parameter_handler',P,P);old=seth(h)
seed=(w/'challenge.bin').read_bytes()
result=[]
def add(*a):result.extend(map(int,a))
def call(fn,*args):
 ep[0]=0;r=fn(*args);add(r,ep[0] if r<0 else 0)
def check(path,fd=None):
 buf=(c.c_ubyte*80)(*([165]*80))
 base=c.addressof(buf)+8
 if fd is None:rc=stat(path,base)
 else:rc=fstat(fd,base)
 mode=c.c_ushort.from_address(base+6).value
 size=(L.from_address(base+24) if fd is None else I.from_address(base+20)).value
 add(rc,mode&0xf180,size,buf[7],buf[64 if fd is None else 56])
try:
 with tempfile.TemporaryDirectory() as root:
    saved=os.getcwd();os.chdir(root)
    try:
        # The guest volume set is a single C: drive.
        add(4,0)
        call(mkdir,b'Stream test');call(mkdir,b'Stream test')
        check('Stream test')
        os.chdir('Stream test')
        add(0)
        for drive in (0,ord(os.path.splitdrive(os.getcwd())[0][0].upper())-64):
            buf=c.create_unicode_buffer(512);a=c.addressof(buf)
            add(cwd(drive,a,512)==a,buf.value==os.getcwd())
        ep[0]=0;add(not cwd(0,a,3),ep[0])
        x=cwd(0,None,0);add(c.wstring_at(x)==os.getcwd());free(x)
        buf=c.create_string_buffer(1024)
        rel=b'..\\Stream test\\.\\sample.dat'
        add(full(buf,rel,1024)==c.addressof(buf),buf.value==os.fsencode(os.path.abspath('sample.dat')))
        ep[0]=0;add(not full(buf,rel,4),ep[0])
        x=full(None,rel,0);add(c.string_at(x)==os.fsencode(os.path.abspath('sample.dat')));free(x)
        fd=o('sample.dat',0x8301,384);add(fd>=3,write(fd,seed,len(seed)),close(fd))
        fd=o('sample.dat',0x8000,0);add(fd>=3);check('',fd);add(close(fd))
        call(fstat,fd,buf);call(fstat,-1,buf)
        check('sample.dat');call(chmod,'sample.dat',256);check('sample.dat')
        add(1)
        call(rm,b'sample.dat')
        call(chmod,'sample.dat',384);check('sample.dat')
        add(0)
        call(rm,b'sample.dat');call(rm,b'sample.dat')
        call(stat,'sample.dat',buf)
        os.chdir(root);add(0);call(rmdir,'Stream test')
    finally:os.chdir(saved)
 name=b'ENGACER_QA_TEST_CRT634'
 for value in (b'CaseTest-123',b'Y',b''):
    add(put(name,value))
    for n in (0,3,32):
        buf=(c.c_ubyte*40)(*([165]*40));required=H(999)
        rc=get(c.byref(required),c.addressof(buf)+4 if n else None,n,name.lower())
        add(rc,required.value,*buf)
    add(len(value),1)
finally:seth(old)
p=w/'expected.json'
if p.exists():assert result==json.loads(p.read_bytes())
else:p.write_text(json.dumps(result))
print(len(result),'C-locale reference fields',result[:68])

