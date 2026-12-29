from pathlib import Path
import zlib,struct,hashlib,copy,re,json,sys
if not __debug__:raise RuntimeError('Run without -O')
w=Path(__file__).resolve().parent
def sha(data):return hashlib.sha256(data).hexdigest()
raw=json.loads((w/'report.json').read_bytes())
def verify(r):
 challenge=r['challenge'].encode()
 assert re.fullmatch(rb'native [a-f0-9]{36}',challenge)
 assert r['proof']['source_sha256']==r['proof']['clone_sha256']==json.loads((w/'base.json').read_bytes())['disk']
 assert len(r['source'])==40 and len(r['build'])==32
 assert r['refusals']==['Read access denied. Your current document is kept.']*2
 assert set(r['boots'])=={'boot1','boot2','boot3'}
 for tag,cpu in r['boots'].items():
  assert sorted(cpu)==[0,1]
  text=(w/(tag+'.log')).read_text()
  assert 'M7_DESKTOP_READY build='+r['build'] in text
  assert not re.search(r'(?i)\b1117\b|0x0*45d\b',text)
  assert text.count('M7_DOCUMENT_SAVE_FAILED')==(tag!='boot3')
  assert text.count('M7_DOCUMENT_SAVED')==(tag!='boot2')
 rows=['prepared','restricted','control-open','control-save']
 for n in ('boot1','boot2','boot3'):
  if n=='boot3':rows.append('restored')
  rows.extend([n+'-read',n+'-write-open',n+'-write-save',n+'-end'])
 assert list(r['banks'])==rows
 prior=0
 for tag in rows:
  banks=r['banks'][tag]
  assert [b['bank'] for b in banks]==[0,1]
  for b in banks:
   hd=bytes.fromhex(b['header'])
   assert len(hd)==4096 and hd[:8]==b'ENGINEV6'
   ver,size,blocks,gen,num,crc=struct.unpack_from('<IIQQII',hd,8)
   assert ver==b['version'] and size==280 and blocks>1696 and gen==b['generation'] and num==12288 and zlib.crc32(hd[:-4])==int.from_bytes(hd[-4:],'little')
   assert ver in (3,4) and hd[40:48]==(b'EGRW0001' if ver==4 else bytes(8))
   for file,x in b['samples'].items():
    data=bytes.fromhex(x['raw'])
    i=x['index']
    assert 0<=i<num and hd[64+i//4]>>(2*(i%4))&3==x['mask']
    assert x['sha256']==sha(data) and x['crc']==zlib.crc32(data)
  latest=max(banks,key=lambda b:b['generation'])
  assert latest['generation']>=prior
  prior=latest['generation']
  files=latest['samples']
  keys=['Open.txt','NoWrite.txt','NoRead.txt']
  assert set(files)==set(keys)
  restricted=tag!='prepared' and rows.index(tag)<rows.index('restored')
  assert [files[k]['mask'] for k in keys]==([0,2,1] if restricted else [0]*3)
  assert latest['version']==(4 if restricted else 3)
  expected=[challenge+(b' alpha' if rows.index(tag)>=rows.index('control-save') else b''),challenge+(b' omega' if tag in ('boot3-write-save','boot3-end') else b''),challenge]
  assert [bytes.fromhex(files[k]['raw']) for k in keys]==expected
  if tag.endswith(('-read','-open','-save')):
   a=r['actions'][tag]
   assert a['png']==sha((w/(tag+'.png')).read_bytes())
   expected=challenge
   if tag.endswith('-read') and restricted:expected=b''
   if tag.endswith('-save'):
    expected+=b' alpha' if tag=='control-save' else b' omega'
    denied=tag not in ('control-save','boot3-write-save')
    assert ('M7_DOCUMENT_SAVE_FAILED' if denied else 'M7_DOCUMENT_SAVED') in a['log']
    assert bool(a['dirty'])==denied
    assert a['write_denial']==denied and a['write_allowed']!=denied
   assert bytes.fromhex(a['text'])==expected and a['length']==len(expected)
verify(raw)
def reject(r):
 try:verify(r)
 except AssertionError:return
 raise ValueError('accepted mutation')
n=0
for tag in raw['actions']:
 for key in ['text','png','length']:
  r=copy.deepcopy(raw);r['actions'][tag][key]=0 if key=='length' and raw['actions'][tag][key]!=0 else ('ff' if key!='length' else 1)
  reject(r);n+=1
for tag,banks in raw['banks'].items():
 for file in ('Open.txt','NoWrite.txt','NoRead.txt'):
  for key in ('mask','raw'):
   r=copy.deepcopy(raw);v=max(r['banks'][tag],key=lambda b:b['generation'])['samples'][file]
   v[key]=v[key]^1 if key=='mask' else 'ff'
   reject(r);n+=1
for boot in raw['boots']:
 r=copy.deepcopy(raw);r['boots'][boot]=[0];reject(r);n+=1
print('Three fresh guest boots, ordinary native editor, access rejection and restoration confirmed, no observed 1117.',n,'altered records rejected.')

