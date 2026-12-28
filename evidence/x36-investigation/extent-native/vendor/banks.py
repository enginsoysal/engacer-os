from base import *
import sys,json,time,zlib,hashlib
if not __debug__:raise RuntimeError('No -O')
w=Path(__file__).parent
def read(f,t):
 pos,n,crc,k=t
 f.seek(pos)
 hsh=hashlib.sha256()
 value=0
 while n:
  data=f.read(min(n,1024*1024))
  if not data:return
  hsh.update(data)
  value=zlib.crc32(data,value)
  n-=len(data)
 if value!=crc:return
 return hsh.hexdigest()
for name in ('firefox','thunderbird'):
 disk=Path((Path('../dev36')/('xtq'+name)/'disk').read_text()).resolve()
 assert disk.is_relative_to((w/'scratch').resolve()) and disk.name=='owned.img'

 import struct
 with disk.open('rb') as f:
    for bank in range(2):
        f.seek(512*2369536+4096*841*bank)
        header=f.read(4096)
        table=f.read(12288*280)
        assert header[:8]==b'ENGINEV6' and struct.unpack_from('<II',header,32)==(12288,zlib.crc32(table)) and struct.unpack_from('<I',header,4092)[0]==zlib.crc32(header[:4092])
        gen=struct.unpack_from('<Q',header,24)[0]
        print(name,bank,gen)
        for path,first,n,c,k in struct.iter_unpack('<256sQQII',table):
            p=path.split(b'\0')[0].decode()
            if k!=1 or '/.Engacer/Temp/' not in p or not p.endswith('/core/xul.dll'):continue
            digest=read(f,(512*2369536+4096*first,n,c,k))
            print(name,gen,n,digest)
            if digest:
                (w/(name+'-transient-'+str(gen)+'.json')).write_text(json.dumps(dict(generations=[gen],files={p:[n,digest]}),indent=2))


