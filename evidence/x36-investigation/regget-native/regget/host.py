from pathlib import Path
import ctypes as c,json,uuid,os,struct
w=Path(__file__).parent
os.environ['QA_VAL_36']='Y7'
reg=c.WinDLL('advapi32')
p=c.c_void_p
U=c.c_ulong
def create(k,name):
 child=p();status=reg.RegCreateKeyExW(k,name,0,None,1,0x2001f,None,c.byref(child),None)
 assert status==0,status
 return child
parent=p(-2147483647)
key='Software\\QA'+uuid.uuid4().hex
base=create(parent,key)
try:
 sub=create(base,'Nest')
 try:
    seed=(w/'challenge.bin').read_bytes()
    for handle,name,t,b in [(base,'Text',1,'ÁV36\0'.encode('utf-16le')),(base,'N',4,seed[:4]),(base,'Bin',3,seed[4:11]),(base,'Big',11,seed[12:20]),(base,'Env',2,'%QA_VAL_36%\\tail\0'.encode('utf-16le')),(sub,None,1,'Child\0'.encode('utf-16le'))]:
        assert reg.RegSetValueExW(handle,name,0,t,b,len(b))==0
    cases=[(0,'text',2,48),(0,'TEXT',65535,10),(0,'Text',2,4),(0,'Text',2,-1),(0,'Text',0x20000002,4),(0,'N',16,4),(0,'N',2,8),(0,'N',0x20000002,8),(0,'N',16,3),(0,'N',16,-1),(0,'Bin',8,7),(0,'Big',64,8),(1,None,2,48),(2,None,65535,48),(0,'Env',65535,48),(0,'Env',0x10000004,48),(0,'Env',2,48),(0,'Missing',65535,40),(0,'Missing',0x2000ffff,40),(0,'Bin',0x20000008,5),(0,'Text',0,48)]
    rows=[];lines=[]
    for mode,name,flag,cap in cases:
        out=(c.c_ubyte*56)(*([0xac]*56));kind=U(0xdead);n=U(max(0,cap))
        res=reg.RegGetValueW(sub if mode==2 else base,'Nest' if mode==1 else None,name,flag,c.byref(kind),c.byref(out,4) if cap>=0 else None,c.byref(n))
        rows.append([res,kind.value,n.value,bytes(out).hex()])
        lines.append('{%d,%s,%d,%d},'%(mode,'L"'+name+'"' if name else '0',flag,cap))
    for file,value in [('cases.h','\n'.join(lines)+'\n'),('oracle.json',json.dumps(rows,indent=2)+'\n')]:
        path=w/file
        if path.exists():assert path.read_text()==value
        else:path.write_text(value)
 finally:
    reg.RegCloseKey(sub)
    assert reg.RegDeleteKeyW(base,'Nest')==0
finally:
 reg.RegCloseKey(base)
 assert reg.RegDeleteKeyW(parent,key)==0
