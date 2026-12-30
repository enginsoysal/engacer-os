from pathlib import Path
import copy,struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(c,msg):
 if not c:raise ValueError(msg)
refs=read('expected.json')
need(len(refs)==27 and {v['i'] for v in refs}==set(range(27)),'windows observations')
docs='/Users/Owner/Documents/'
def compare(raw):
 need(len(raw)==3584,'complete rows')
 changes=[]
 for i,(rc,err,b) in enumerate(struct.iter_unpack('<ii104s',raw)):
    if i<27:
        v=refs[i];ref=bytes.fromhex(v['raw'])
        need(len(ref)==104,'reference row')
        if rc!=v['result'] or err!=v['errno']:changes.append((i,'result+errno',v['result'],v['errno'],rc,err))
        if b!=ref:changes.append((i,'output',[(idx-4,left,right) for idx,(left,right) in enumerate(zip(ref,b)) if left!=right]))
        cap=v['size']
    else:
        cap=24
        need(rc==-1 and err==(34 if i==30 else 22) and b[4]==0,f'unsupported {i} {rc} {err} {b[4]}')
    need(b[:4]==b'\xa5'*4 and b[4+cap:]==b'\xa5'*(100-cap),f'outside buffer {i}')
 return changes
if __name__=='__main__':
 x=read('vri64/result/observation.json')
 print(compare(bytes.fromhex(x['run']['disk']['hashes'][docs+'report.bin']['hex'])))

