from base import *
import struct,hashlib,zlib,ctypes as ct,fixture1 as ft
if not __debug__:raise RuntimeError('Assertions required')
src=w/sys.argv[1]
disk=Path((src/'localdisk').read_text())
assert disk.name=='owned.img' and disk.is_relative_to(w/'scratch')
report=json.loads((src/'report.json').read_bytes())
logs=(src/'boot1.log').read_text()
assert 'M128_PICKER_OPEN' in logs and 'M7_DOCUMENT_SAVE' not in logs
rows=[]
with disk.open('rb') as f:
 for bank in (0,1):
  f.seek(2369536*512+841*4096*bank)
  head=f.read(4096);table=f.read(12288*280)
  gen=int.from_bytes(head[24:32],'little')
  expected=int.from_bytes(head[36:40],'little')
  actual=zlib.crc32(table)
  assert zlib.crc32(head[:-4])==int.from_bytes(head[-4:],'little')
  rows.append(dict(bank=bank,generation=gen,expected=expected,actual=actual,header=head.hex()))
print([(x['bank'],x['generation'],x['expected']==x['actual']) for x in rows])
assert sum(x['expected']==x['actual'] for x in rows)==1
ft.ROOT=src/'local-fixture'
vclass=ft.types.Volume
if ct.sizeof(vclass)<56+3*12288*280+24576+6144:
 class V(vclass):_fields_=[('aclpad',ct.c_uint8*6144)]
 ft.types.Volume=V
oldcmd=ft.command
def hook(args):
 if '/dll' in args:args+=['/export:v6_get_denied36']
 oldcmd(args)
ft.command=hook
lib=ft.library()
lib.v6_get_denied36.argtypes=[ct.POINTER(ft.types.Volume),ct.c_char_p,ct.POINTER(ct.c_uint)]
vol=ft.StoppedDisk(disk,lib)
try:
 gen=vol.volume.generation
 assert gen>=max(x['generation'] for x in report['banks']['restricted'])
 got=ct.c_uint(19)
 selected={}
 for name,mask in zip(('Open.txt','NoWrite.txt','NoRead.txt'),(0,2,1)):
  path=('/Users/Owner/Documents/'+name).encode()
  assert lib.v6_get_denied36(ct.byref(vol.volume),path,ct.byref(got))==0 and got.value==mask
  buf=ct.create_string_buffer(128)
  n=ct.c_uint(99)
  rc=lib.v6_read(ct.byref(vol.volume),path,0,buf,128,ct.byref(n))
  assert rc==(10 if mask==1 else 0)
  assert buf.value==(b'' if mask==1 else report['challenge'].encode())
  selected[name]=dict(mask=got.value,read=rc,n=n.value,data=buf.value.hex())
 print(gen,selected)
 (src/'recovered.json').write_text(json.dumps(dict(banks=rows,generation=gen,files=selected),indent=2))
finally:vol.close()
