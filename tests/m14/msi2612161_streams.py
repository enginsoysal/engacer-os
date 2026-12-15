"""Report PE machine fields from full-size CFB v4 streams without launching installers."""
import hashlib
import json
from pathlib import Path
import struct
import sys

def word(data, offset):
    return struct.unpack_from('<I',data,offset)[0]

def inspect(path):
    data=Path(path).read_bytes()
    assert data[:8]==bytes.fromhex('d0cf11e0a1b11ae1')
    assert struct.unpack_from('<H',data,30)[0]==12 and word(data,72)==0
    def sector(i):
        assert i<len(data)//4096-1
        return data[(i+1)*4096:(i+2)*4096]
    fat=b''.join(sector(word(data,76+i*4)) for i in range(word(data,44)))
    def chain(i):
        seen=set()
        while i!=0xfffffffe:
            assert i not in seen
            seen.add(i)
            yield sector(i)
            i=word(fat,i*4)
    def decode(text):
        chars='0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz._'
        name=''
        for c in text:
            n=ord(c)
            if 0x3800<=n<0x4800:
                name+=chars[n%64]+chars[(n-0x3800)//64]
            elif 0x4800<=n<0x4840:
                name+=chars[n-0x4800]
            else:
                name+=c
        return name
    directory=b''.join(chain(word(data,48)))
    result=[]
    for j in range(128,len(directory),128):
        e=directory[j:j+128]
        size=word(e,120)
        if e[66]!=2 or size<4096:continue
        first=word(e,116)
        if sector(first)[:2]!=b'MZ':continue
        body=b''.join(chain(first))[:size]
        assert len(body)==size
        off=word(body,60)
        assert body[off:off+4]==b'PE\0\0'
        name=decode(e[:64].decode('utf-16le').split('\0')[0])
        result.append(dict(name=name,bytes=size,sha256=hashlib.sha256(body).hexdigest(),
                           machine=hex(struct.unpack_from('<H',body,off+4)[0])))
    return dict(package=Path(path).name,sha256=hashlib.sha256(data).hexdigest(),pe_streams=result)

if __name__=='__main__':
    print(json.dumps([inspect(path) for path in sys.argv[1:]],indent=2))
