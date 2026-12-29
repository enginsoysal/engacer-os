from pathlib import Path
import zlib,struct,json,hashlib
def read_banks(disk):
    with disk.open('rb') as f:
        f.seek(1024+4*128+32)
        start,last=struct.unpack('<QQ',f.read(16))
        assert start==2369536 and last<f.seek(0,2)//512
        banks=[]
        for offset in (0,841):
            f.seek(512*start+4096*offset)
            data=f.read(4096+12288*280)
            banks.append(zlib.compress(data,9).hex())
    return banks
def check(banks,row):
    good=[]
    for encoded in banks:
        raw=zlib.decompress(bytes.fromhex(encoded))
        h,table=raw[:4096],raw[4096:]
        if h[:8]!=b'ENGINEV6' or struct.unpack_from('<II',h,32)!=(12288,zlib.crc32(table)) or struct.unpack_from('<I',h,4092)[0]!=zlib.crc32(h[:4092]):raise ValueError('catalog integrity')
        good.append((struct.unpack_from('<Q',h,24)[0],table))
    gen,tab=max(good)
    end=row['boot1-end']
    if end['generation']!=gen:raise ValueError(('wrong generation',gen,end['generation']))
    records={p.split(b'\0')[0].decode():(start,n,crc,kind) for p,start,n,crc,kind in struct.iter_unpack('<256sQQII',tab) if kind}
    if sorted(records)!=end['files']:raise ValueError('disk contents mismatch')
    run=row['run']
    before=run['catalogs'][run['storage'][0]]['files']
    names=sorted(n for n,v in records.items() if v[3]==2 and n not in before)
    print(gen,[(n,records[n]) for n in names])
    return records,names
if __name__=='__main__':
    w=Path(__file__).parent
    for target in ['spc32','spc64']:
        d=w/target/'result'
        disk=Path((d/'disk').read_text())
        banks=read_banks(disk)
        check(banks,json.loads((d/'observation.json').read_bytes()))
        (d/'final-catalogs.json').write_text(json.dumps(banks)+'\n')

