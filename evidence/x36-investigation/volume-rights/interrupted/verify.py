from pathlib import Path
import zlib,struct,json,re,copy
if not __debug__:raise RuntimeError('No -O')
w=Path(__file__).resolve().parent
def check(d,observed):
 report=json.loads((d/'report.json').read_bytes())
 serial=(d/'boot1.log').read_text()
 assert 'M7_DESKTOP_READY build='+report['build'] in serial
 assert 'M7_DOCUMENT_SAVE' not in serial and 'M128_PICKER_OPEN' in serial
 assert not re.search(r'\b1117\b|0x0*45d\b',serial,re.I)
 assert report['build']=='47ed32517c25018af362f3b06cb5465a'
 valid=[]
 for bank in (0,1):
  data=zlib.decompress((d/(str(bank)+'.z')).read_bytes())
  assert len(data)==4096*841
  head,table=data[:4096],data[4096:]
  row=observed['banks'][bank]
  assert head==bytes.fromhex(row['header'])
  assert head[:8]==b'ENGINEV6' and head[40:48]==b'EGRW0001' and zlib.crc32(head[:-4])==int.from_bytes(head[-4:],'little')
  assert row['bank']==bank and row['generation']==int.from_bytes(head[24:32],'little')
  assert row['expected']==int.from_bytes(head[36:40],'little') and row['actual']==zlib.crc32(table)
  if row['actual']==row['expected']:valid.append((row['generation'],head,table))
 assert len(valid)==1
 generation,hd,tab=valid[0]
 assert generation==observed['generation']
 for n,mask in zip(('Open.txt','NoWrite.txt','NoRead.txt'),(0,2,1)):
  entries=[(i,size,crc) for i,(name,first,size,crc,kind) in enumerate(struct.iter_unpack('<256sQQII',tab)) if name.split(b'\0')[0]==('/Users/Owner/Documents/'+n).encode() and kind==1]
  assert len(entries)==1
  i,size,crc=entries[0]
  seed=report['challenge'].encode()
  assert size==len(seed) and crc==zlib.crc32(seed)
  v=observed['files'][n]
  assert v['mask']==mask==hd[64+i//4]>>(2*(i%4))&3
  assert v['read']==(10 if mask==1 else 0)
  assert bytes.fromhex(v['data'])==(b'' if mask==1 else seed)
  assert v['n']==len(bytes.fromhex(v['data']))
 print(d.name,'one complete bank, selected generation',generation)
for name in ('run1','run2'):
 d=w/name
 observed=json.loads((d/'recovered.json').read_bytes())
 check(d,observed)
 for field in ('mask','read','n'):
  altered=copy.deepcopy(observed)
  altered['files']['NoRead.txt'][field]^=1
  try:check(d,altered)
  except AssertionError:continue
  raise ValueError(field)
print('six altered recovery observations rejected')
