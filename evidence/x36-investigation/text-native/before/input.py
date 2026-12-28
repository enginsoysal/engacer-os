from pathlib import Path
import struct,json,secrets,ctypes,platform
w=Path(__file__).parent
rows=[]
def wide(text):return text.encode('utf-16le','surrogatepass')
def add(name,k,data,cp=0,flags=0,n=0,capacity=0,opt=0):
    assert len(data)<=128
    rows.append(dict(name=name,kind=k,cp=cp,flags=flags,n=n,capacity=capacity,opt=opt,data=data.hex()))
def group(name,k,cp,flags,n,buf,required,opt=0):
    for tag,cap in [('query',0),('short',required-1),('fit',required),('room',32)]:
        add(name+'-'+tag,k,buf,cp,flags,n,cap,opt)
sample='Qé€🌍漢'+secrets.token_hex(3)
for k in (0,1):
    for enc,cp,flags,text in [('utf8',65001,8 if not k else 128,sample),('cp1252',1252,0 if not k else 1024,'é€Ÿ–A£')]:
        for tag,terminated,value in [('nul',True,text+'\0'),('explicit',False,text),('inner',False,'A\0B'+text)]:
            a,b=value.encode(enc),wide(value)
            source=b if k else a
            req=len(a) if k else len(b)//2
            group(('wc-' if k else 'mb-')+enc+'-'+tag,k,cp,flags,-1 if terminated else (len(b)//2 if k else len(a)),source+(wide('!') if k else b'!'),req,1 if cp==1252 and k else 0)
for i,b in enumerate([b'\xc0\xaf',b'\x80',b'\xed\xa0\x80',b'\xf0\x9f\x8c',b'\xf4\x90\x80\x80',b'A\xe2\x82',b'\xe2A\x80']):
    for cap in (0,32):add(f'bad-mb-{i}-{cap}',0,b,65001,8,len(b),cap)
for i,t in enumerate(['\ud800','\udfff','A\ud800B','\ud800\ud83c\udf0d']):
    for cap in (0,32):
        add(f'bad-wc-{i}-{cap}',1,wide(t),65001,128,len(t),cap)
        add(f'permissive-wc-{i}-{cap}',1,wide(t),65001,0,len(t),cap)
for i,b in enumerate([b'A\xf0\x9f\x8c',b'\x80Z',b'\xc0\xaf',b'A\xe2B']):
    add(f'permissive-mb-{i}',0,b,65001,0,len(b),32)
group('wc-cp1252-substitute',1,1252,1024,3,wide('A☃B'),3,3)
for k in (0,1):
    data=wide('A') if k else b'A'
    add(f'zero-length-{k}',k,data,65001,0,0,8)
    add(f'null-output-{k}',k,data,65001,0,1,8,4)
    add(f'null-source-{k}',k,data,65001,0,1,8,8)
add('invalid-default-utf8',1,wide('X'),65001,0,1,8,3)
for a,b in [('',''),('é🌍','€漢'),('abc','abc'),('abc','abcd'),('abcd','abc'),('xyz','abc'),('abc','xyz'),('a\0b','a')]:
    for k in (2,3,4):add('string-'+str(len(rows)),k,wide(a+'\0').ljust(64,b'\0')+wide(b+'\0'))
for i,(a,b) in enumerate([(0,0),(1,0),(0,1),(2**32-1,2**32),(2**63-1,2**63),(2**64-1,0),(2**64-1,2**64-1)]+[(secrets.randbits(64),secrets.randbits(64)) for _ in range(25)]):
    add(f'filetime-{i}',5,struct.pack('<QQ',a,b))
assert len(rows)<=256
(w/'challenge.bin').write_bytes(b''.join(struct.pack('<IIIiiI128s',x['kind'],x['cp'],x['flags'],x['n'],x['capacity'],x['opt'],bytes.fromhex(x['data'])) for x in rows))
(w/'vectors.json').write_text(json.dumps(rows,indent=2))
print('vectors',len(rows))

