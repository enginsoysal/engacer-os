"""Increase free space only on a newly cloned, stopped 2 GiB tester disk.
Development fixture only. No installation or supported resize claim."""
import struct,zlib
from pathlib import Path
def capacity(disk):
 assert __debug__ and disk.name=='owned.img'
 assert disk.resolve().is_relative_to((Path(__file__).parent/'scratch').resolve())
 old=4194304;new=old*2
 assert disk.stat().st_size==old*512
 with disk.open('r+b') as f:
  def read(lba,size=512):
   f.seek(lba*512);return bytearray(f.read(size))
  def put(lba,b):
   f.seek(lba*512);assert f.write(b)==len(b)
   assert read(lba,len(b))==b
  def crc(b):struct.pack_into('<I',b,len(b)-4,zlib.crc32(b[:-4]))
  mbr=read(0);assert mbr[450]==238
  struct.pack_into('<I',mbr,458,new-1)
  table=read(2,16384)
  assert table==read(old-33,16384) and not any(table[5*128:])
  first,last=struct.unpack_from('<QQ',table,4*128+32)
  assert first==2369536 and last==old-2049
  end=new-2049
  struct.pack_into('<Q',table,4*128+40,end)
  a,b=read(1),read(old-1)
  for header,cur,other,entries in [(a,1,new-1,2),(b,new-1,1,new-33)]:
   assert header[:8]==b'EFI PART'
   struct.pack_into('<QQQQ',header,24,cur,other,34,new-34)
   struct.pack_into('<Q',header,72,entries)
   struct.pack_into('<I',header,88,zlib.crc32(table))
   struct.pack_into('<I',header,16,0)
   struct.pack_into('<I',header,16,zlib.crc32(header[:92]))
  f.truncate(new*512)
  put(0,mbr);put(1,a);put(2,table);put(new-33,table);put(new-1,b)
  put(old-33,bytes(33*512))
  for sector in (40,41,42):
   r=read(sector)
   if r[:8]!=b'ENGINEI6':continue
   assert zlib.crc32(r[:-4])==struct.unpack_from('<I',r,508)[0]
   struct.pack_into('<Q',r,8,new);crc(r);put(sector,r)
  for bank in (0,841):
   sector=first+bank*8
   r=read(sector,4096)
   assert r[:8]==b'ENGINEV6' and struct.unpack_from('<Q',r,16)[0]==(last-first+1)//8
   assert zlib.crc32(r[:-4])==struct.unpack_from('<I',r,4092)[0]
   struct.pack_into('<Q',r,16,(end-first+1)//8);crc(r);put(sector,r)
 return dict(old_sectors=old,new_sectors=new,first=first,last=end)
