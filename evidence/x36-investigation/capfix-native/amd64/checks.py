from pathlib import Path
import re,struct,json,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(c,msg):
 if not c:raise ValueError(msg)
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
contracts={
 'core-version-l1-1-0':['VerQueryValueW'],
 'core-version-l1-1-1':['GetFileVersionInfoSizeW','GetFileVersionInfoW'],
 'core-heap-l2-1-0':['LocalFree'],
 'core-errorhandling-l1-1-1':['AddVectoredExceptionHandler','RemoveVectoredExceptionHandler'],
 'crt-heap-l1-1-0':['calloc','free','malloc'],
 'crt-string-l1-1-0':['strcpy_s','strncmp'],
 'crt-convert-l1-1-0':['atol']}
def imports(name):
 s=(w/'vri64'/(name+'.exe.txt')).read_text()
 need('Arch: x86_64' in s,'wrong target')
 return {m[1]:sorted(re.findall('Symbol: ([^ ]+) ',m[2])) for m in re.finditer(r'Name: api-ms-win-(\S+)\.dll\n([^}]+)',s)}
need(imports('vriqa')==contracts,'positive imports')
for exe,dll,symbol in [('abortqa','crt-runtime-l1-1-0','abort'),('terminateqa','crt-runtime-l1-1-0','terminate'),('misroute','core-version-l1-1-0','GetFileVersionInfoSizeW'),('typo','crt-convert-l1-1-0','AtoL')]:
 need(imports(exe)=={dll:[symbol]},exe)
v=read('vri64/windows.json')
need(v['sha256']==read('vri64/fixtures.json')['vriqa']['files']['vriqa.exe'],'Windows checked different PE')
need(bytes.fromhex(v['version']).decode('utf-16le')=='.'.join(map(str,seed[64:68]))+'\x00','version input')
exp=[0]*256
exp[:2]=[64,10]
exp[20:26]=[v['raw'],0,0,1,173,v['raw']]
for off,name in zip([32,56,80,104],['root','translation','version','product']):
 value=bytes.fromhex(v[name])
 exp[off:off+4]=[1,0,len(value)//(2 if off>=80 else 1),1]
 exp[off+4:off+24]=struct.unpack('<20I',value.ljust(80,b'\0'))
exp[130:137]=[1,0,sum((seed*33)[:4097]),0,0,1,6]
exp[140:148]=[1,1,1,0,sum((seed*65)[:8201]),sum((seed*69)[7:7+67*129]),0,88]
for ch in b'A-bC1234\0':exp[148]=(31*exp[148]+ch)&0xffffffff
exp[149:154]=[34,0,0,1,1]
for i,(txt,val,err) in enumerate(read('hostcrt.json')):exp[160+2*i:162+2*i]=[val&0xffffffff,err]
param=0x5c123400+seed[5]
exp[180:193]=[1,1,1,1,param,1,1,2,param+1,1,0,0,87]
def report(x):
 a=x['run']['disk']['hashes'][docs+'report.bin']
 raw=bytes.fromhex(a['hex'])
 need(len(raw)==1024 and sha(raw)==a['sha256'],'report integrity')
 actual=struct.unpack('<256I',raw)
 diff=[(i,e,y) for i,(e,y) in enumerate(zip(exp,actual)) if y!=e]
 host=read('bounded.json')
 need(host[0]==dict(capacity=8,result=0,error=122,prefix='0000000000000000',preserved=True),'wrong independent baseline')
 need(exp[129]==host[0]['result'],'small buffer expectation')
 need(not diff,'expected host result including rejected 8-byte capacity, got '+repr(diff))
 if 'boot1-end' in x:need(x['boot1-end']['hashes'][docs+'report.bin']==a,'result persistence')
if __name__=='__main__':
 report(read('vri64/result/observation.json'))


