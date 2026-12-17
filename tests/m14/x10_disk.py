"""Read version 3 bytes without mounting them through Engacer code."""
from collections import Counter
import hashlib
import json
from pathlib import Path
import struct
import zlib

def require(value,detail):
    if not value:
        raise ValueError(detail)

def catalog(stream):
    stream.seek(1024+4*128+32)
    start,last=struct.unpack('<QQ',stream.read(16))
    require(start==2369536 and start<last<stream.seek(0,2)//512,'partition')
    blocks=(last-start+1)//8
    banks=[]
    for bank in range(2):
        stream.seek(512*start+4096*841*bank)
        h=stream.read(4096)
        table=stream.read(12288*280)
        if (h[:8]==b'ENGINEV6' and struct.unpack_from('<IIQ',h,8)==(3,280,blocks)
                and struct.unpack_from('<II',h,32)==(12288,zlib.crc32(table))
                and struct.unpack_from('<I',h,4092)[0]==zlib.crc32(h[:4092])):
            banks.append((struct.unpack_from('<Q',h,24)[0],bank,table))
    require(banks,'no valid v3 catalog')
    generation,bank,table=max(banks)
    records={}
    for path,first,n,crc,kind in struct.iter_unpack('<256sQQII',table):
        if not kind:continue
        name=path.split(b'\0')[0].decode()
        require(kind in (1,2) and name not in records,name)
        if n:require(1696<=first<blocks and n<=(blocks-first)*4096,name)
        records[name]=(512*start+4096*first,n,crc,kind)
    return generation,records

def read(stream,entry):
    pos,n,crc,kind=entry
    require(kind==1,'expected file')
    stream.seek(pos)
    data=stream.read(n)
    require(len(data)==n and zlib.crc32(data)==crc,'bad file checksum')
    return data

def verify_install(disk):
    expected=json.loads((Path(__file__).resolve().parents[2]/'evidence/x10/cab-host.json').read_bytes())['sha256']
    with disk.open('rb') as f:
        generation,entries=catalog(f)
        exe,=[k for k in entries if k.startswith('/Applications/Windows/') and k.endswith('/bin/cmake.exe')]
        root=exe[:-len('/bin/cmake.exe')]
        require(root+'/product.bin' in entries,'no product record')
        hashes={}
        for path,entry in entries.items():
            if entry[3]==1 and path.startswith(root+'/'):
                hashes[path]=hashlib.sha256(read(f,entry)).hexdigest()
        require(hashes[exe]==expected['CM_FP_bin.cmake.exe'],'wrong cmake executable')
        missing=Counter(expected.values())-Counter(hashes.values())
        require(not missing,('missing payloads',sum(missing.values())))
        return dict(root=root,generation=generation,matched=len(expected),executable=hashes[exe])
