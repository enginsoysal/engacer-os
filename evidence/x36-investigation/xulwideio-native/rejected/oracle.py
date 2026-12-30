from pathlib import Path
import ctypes as c,json,tempfile,sys
w=Path(__file__).parent
seed=(w/'challenge.bin').read_bytes()
v=int.from_bytes(seed[:8],'little')
u=c.CDLL('ucrtbase');P,H,I,S,W=c.c_void_p,c.c_uint64,c.c_int,c.c_char_p,c.c_wchar_p
def decl(n,r,*ts):
 f=getattr(u,n);f.argtypes=list(ts);f.restype=r;return f
assert decl('setlocale',S,I,S)(0,b'C')==b'C'
ep=decl('_errno',c.POINTER(I))()
h=c.CFUNCTYPE(None,P,P,P,c.c_uint,H)(lambda *x:None)
seth=decl('_set_thread_local_invalid_parameter_handler',P,P);old=seth(h)
op=decl('_wfopen',P,W,W);close=decl('fclose',I,P)
sf=decl('__stdio_common_vswprintf_s',I,H,P,H,W,P,P)
fw=decl('__stdio_common_vfwprintf',I,H,P,W,P,P)
cases=[];rows=[]
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'own'
 stream=op(str(p),'wb');assert stream
 try:
    for mode in [0,1,2,4]:
        for cap in [1,3,4,5,12,48]:
            cases.append((mode,cap,'%ls',['AbΩ9']))
        cases.append((mode,48,'%.3ls|%I64u|%#x',['Test',v,0xaf]))
        cases.append((mode,0,'%ls/%I64u/%+d Ω\n',['éΩ',v,-17]))
        cases.append((mode,0,'%c%c%c',[65,0,66]))
    lines=[]
    for i,(mode,cap,fmt,values) in enumerate(cases):
        refs=[];args=[];decls=[]
        for z in values:
            if type(z)==str:refs.append(c.create_unicode_buffer(z));args.append(c.addressof(refs[-1]));decls.append('L'+json.dumps(z))
            else:args.append(z);decls.append(hex(z%2**64)+'ULL')
        va=(H*len(args))(*args)
        buf=(c.c_ubyte*112)(*([165]*112))
        ep[0]=0
        rc=sf(mode,c.byref(buf,8),cap,fmt,None,va) if cap else fw(mode,stream,fmt,None,va)
        rows.append([rc,ep[0],bytes(buf).hex()])
        lines.append(' call(%d,%d,%d,L%s,%s);'%(i,mode,cap,json.dumps(fmt),','.join(decls)))
 finally:
    seth(old);assert close(stream)==0
 content=p.read_bytes()
for k,s in [('cases.h','\n'.join(lines)+'\n'),('expected.json',json.dumps([rows,content.hex()]))]:
 p=w/k
 if p.exists():assert p.read_text()==s
 else:p.write_text(s)
print(len(rows),len(content),[(rc,e) for rc,e,_ in rows[:9]])

