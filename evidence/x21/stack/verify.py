from pathlib import Path
import hashlib, json,re
w=Path(__file__).resolve().parent
def need(test,msg):
 if not test:raise ValueError(msg)
def read(f):return json.loads((w/f).read_bytes())
def sha(f):return hashlib.sha256((w/f).read_bytes()).hexdigest()
def check(d,log):
 pin=read('../qa/pin.json')
 cfg=read('fixtures.json')['a']
 need(d['iso']==pin['iso'] and d['build']==pin['build'],'media')
 need(d['proof']['source_sha256']==d['proof']['clone_sha256']==read('../qa/base/base.json')['disk'],'clone')
 need(sha('inputs/a/orbit.msi')==cfg['sha256']==d['sha256'],'MSI')
 for f,expected in cfg['files'].items():
  name='/Applications/Windows/'+cfg['product']+'/'+f
  need(sha('inputs/a/'+f+'.bin')==d['after']['hashes'][name]['sha256']==d['final']['hashes'][name]['sha256']==expected,'file')
 need(not re.search(r'(?i)\b1117\b|0x0*45d\b|error_io_device|quarantin',log+(w/'a/install.log').read_text()),'storage')
 x=cfg['seed'];mask=2**32-1
 a=x;b=x+2
 for i in range(1,30):a=((a*1664525+1013904223)^(0x9e3779b9+i))&mask
 for i in range(1,20):b=(((b<<7)|(b>>25))+(i^0x9e3779b9))&mask
 def rows(kind):
  return [[int(v,16) for v in l.split()[1:]] for l in d['worker'].splitlines() if l.startswith(kind+' ')]
 started,ended,children,last=map(rows,'CEXZ')
 need(len(started)==len(ended)==len(children)==3 and len(last)==1,'counts')
 parent=last[0][0];count=x&65535
 need(len({parent,*[e[0] for e in children]})==4,'pids')
 at=0
 for i,expected in enumerate([a,0xc0000005,b]):
  child,teb,pid,tid,sp,top,low,arg,value=children[i]
  need(child==pid and teb==0x5fe00000 and low<=sp<top and top-low==65536 and arg==x+i and value==([a,x+1,b][i]),'thread')
  need(started[i]==[parent,count,child,tid,arg],'start')
  count+=3070
  need(ended[i]==[parent,count,child,tid,expected],'wait')
  if i==1:at=log.index('M8_PROCESS_FAULT vector=0x000000000000000e',at)
  at=log.index(f'M142_CHILD_EXIT pid=0x{child:016x} code=0x{expected:016x}',at)
 need(last==[[parent,count,0,0,0]] and f'M142_ROOT_EXIT pid=0x{parent:016x} code=0x0000000000000000' in log[at:],'continuity')
d=read('a/observation.json');log=(w/'a/guest.log').read_text()
check(d,log)
for bad in [log.replace('M8_PROCESS_FAULT','removed'),log.replace('M142_ROOT_EXIT','removed'),log+' ERROR_IO_DEVICE']:
 try:check(d,bad)
 except ValueError:continue
 raise ValueError('mutation accepted')
for l in (w/'SHA256SUMS').read_text().splitlines():
 expected,path=l.split('  ');need(sha(path)==expected,path)
print('stack failure, continued x64 count, subsequent child and three evidence mutations checked')
