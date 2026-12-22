"""Read version 3 bytes without mounting them through Engacer code."""
import hashlib
import os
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

def verify_payload(stream, entries, ref):
    root = ref['root']
    errors = []
    for relative, expected in sorted(ref['files'].items()):
        path = root + '/' + relative
        entry = entries.get(path)
        if not entry or entry[3] != 1:
            errors.append('missing file ' + path)
            continue
        data = read(stream, entry)
        if len(data) != expected['size'] or hashlib.sha256(data).hexdigest() != expected['sha256']:
            errors.append('wrong content ' + path)
    require(not errors, '\n'.join(errors))


def verify_install(disk, ref=None):
    if ref is None:
        from x10_msi_reference import reference, CMAKE_SHA
        ref = reference(os.environ['CMAKE_MSI'], CMAKE_SHA)
    root = ref['root']
    with disk.open('rb') as f:
        generation,entries=catalog(f)
        verify_payload(f, entries, ref)
        from x10_registration import registration
        product = registration(f, entries, ref)
        result = dict(root=root, generation=generation, matched=len(ref['files']), product=product)
        if 'bin/cmake.exe' in ref['files']:
            result['executable'] = hashlib.sha256(read(f, entries[root+'/bin/cmake.exe'])).hexdigest()
        return result
