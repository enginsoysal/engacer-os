from base import *
import inspect,fixture1 as ft,shutil,re,secrets,time,struct,hashlib,subprocess,zlib,ctypes as ct
from helper261204_baseline_qemu import files
if not __debug__:raise RuntimeError('Assertions required')
src=Path('../../x367/qa/base')
dev=Path('../dev36')
b=Path('build/m14-native')
build=(b/'INIT.BIN').read_bytes()[16:48].decode()
expected=sys.argv[1]
log=Path(sys.argv[2]).read_text()
assert 'Development ESP' in log and build in log
assert subprocess.check_output(['git','rev-parse','HEAD'],text=True).strip()==expected
assert not subprocess.check_output(['git','diff','--name-only',expected,'--','kernel','include','user'],text=True)
sub=Path(sys.argv[3])
out=w/sub
out.mkdir()
desktop.c.OUT=out
orig=h.load(src/'base.json')
work,disk,proof=h.copy_sparse(h.disk(src),'nativeacl')
assert disk.resolve()!=h.disk(src).resolve()
assert proof['source_sha256']==proof['clone_sha256']==orig['disk']
(out/'localdisk').write_text(str(disk))
fn=inspect.getclosurevars(ui.symbol.__wrapped__).nonlocals['base']
fn.__globals__['MAPS74']={k:(b/'kernel.map').read_text() for k in (True,False)}
ui.symbol.cache_clear()
scratch=out/'local-fixture'
shutil.copytree('include',scratch/'include')
shutil.copytree('kernel/storage',scratch/'kernel/storage')
ft.ROOT=scratch
vclass=ft.types.Volume
if ct.sizeof(vclass)<56+3*12288*280+24576+6144:
 class V(vclass):_fields_=[('aclpad',ct.c_uint8*6144)]
 ft.types.Volume=V
oldcmd=ft.command
def hook(args):
 if '/dll' in args:args+=['/export:v6_set_denied36','/export:v6_get_denied36']
 oldcmd(args)
ft.command=hook
lib=ft.library()
ft.command=oldcmd
lib.v6_set_denied36.argtypes=[ct.POINTER(ft.types.Volume),ct.c_char_p,ct.c_uint]
lib.v6_get_denied36.argtypes=[ct.POINTER(ft.types.Volume),ct.c_char_p,ct.POINTER(ct.c_uint)]
docs='/Users/Owner/Documents/'
names=['Open.txt','NoWrite.txt','NoRead.txt']
value=('native '+secrets.token_hex(18)).encode()
report=dict(source=expected,build=build,proof=proof,challenge=value.decode(),runtime={},actions={},banks={},boots={},header=h.sha((scratch/'include/engine/storage/volume6.h').read_bytes()),volume=h.sha((scratch/'kernel/storage/volume6.c').read_bytes()))
def save():
 (out/'report.json').write_text(json.dumps(report,indent=2)+'\n')
def raw(tag):
 with disk.open('rb') as f:
  f.seek(1024+4*128+32)
  start,last=struct.unpack('<QQ',f.read(16))
  assert start==2369536
  banks=[]
  for bank in (0,1):
   f.seek(512*start+4096*841*bank)
   hd=f.read(4096)
   table=f.read(12288*280)
   version,sz,blocks,gen,n,crc=struct.unpack_from('<IIQQII',hd,8)
   assert hd[:8]==b'ENGINEV6' and version in (3,4) and sz==280 and blocks==(last-start+1)//8 and n==12288 and crc==zlib.crc32(table) and int.from_bytes(hd[-4:],'little')==zlib.crc32(hd[:-4])
   assert hd[40:48]==(b'EGRW0001' if version==4 else bytes(8))
   samples={}
   for i,(name,first,size,total,kind) in enumerate(struct.iter_unpack('<256sQQII',table)):
    mask=hd[64+i//4]>>(2*(i%4))&3
    if mask:assert kind==1 and version==4
    name=name.split(b'\0')[0].decode()
    if name not in [docs+n for n in names]:continue
    assert kind==1 and 0<size<2048
    f.seek(512*start+4096*first)
    data=f.read(size)
    assert total==zlib.crc32(data)
    samples[name.split('/')[-1]]=dict(index=i,mask=mask,raw=data.hex(),sha256=h.sha(data),crc=total)
   banks.append(dict(generation=gen,bank=bank,version=version,table_sha256=h.sha(table),header=hd.hex(),samples=samples))
 report['banks'][tag]=banks
 row=max(banks,key=lambda x:x['generation'])
 print(tag,row['generation'],[(k,v['mask'],bytes.fromhex(v['raw'])[-8:]) for k,v in row['samples'].items()],flush=True)
 save()
 return row['samples']
def set_rights(mask):
 vol=ft.StoppedDisk(disk,lib)
 try:
  for name,deny in zip(names,(0,2,1)):
   desired=deny if mask else 0
   path=(docs+name).encode()
   assert lib.v6_set_denied36(ct.byref(vol.volume),path,desired)==0
   got=ct.c_uint(19)
   assert lib.v6_get_denied36(ct.byref(vol.volume),path,ct.byref(got))==0 and got.value==desired
 finally:vol.close()
vol=ft.StoppedDisk(disk,lib)
try:
 for name in names:vol.put(docs+name,value)
 for vp,r in [('/System/Windows/runtime8.elf','WINDOWS8.ELF'),('/System/Windows/Installer/msi.dll','msi147/msi.dll'),('/System/Windows/Installer/msiexec.exe','msi147/msiexec.exe')]:
  data=(b/r).read_bytes()
  vol.put(vp,data)
  report['runtime'][vp]=h.sha(data)
finally:vol.close()
esp=(dev/'esp.bin').read_bytes()
report['esp']=h.sha(esp)
assert disk.name=='owned.img' and 0<len(esp)<32*1024*1024
with disk.open('r+b') as f:
 f.seek(10240*512)
 assert f.read(3)==esp[:3]
 f.seek(10240*512);f.write(esp)
 f.seek(10240*512);assert f.read(len(esp))==esp
 paired=0
 for sector in (41,42):
  f.seek(sector*512)
  r=bytearray(f.read(512))
  if r[:8]!=b'ENGINEI6':continue
  assert r[24:56]==orig['build'].encode() and zlib.crc32(r[:508])==int.from_bytes(r[508:],'little')
  r[24:56]=build.encode()
  r[508:]=zlib.crc32(r[:508]).to_bytes(4,'little')
  f.seek(sector*512);f.write(r)
  paired+=1
 assert paired
raw('prepared')
set_rights(True)
raw('restricted')
exec((w/'guest.py').read_text('utf-8-sig'))

