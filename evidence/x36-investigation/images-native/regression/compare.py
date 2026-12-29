"""Pass three archived probe directories in chronological order as arguments."""
from pathlib import Path
import hashlib,sys,json

def need(test,why):
    if not test:raise ValueError(why)
def digest(f):return hashlib.sha256(f.read_bytes()).hexdigest()
roots=[Path(arg) for arg in sys.argv[1:]]
need(len(roots)==3,'pass the original, clip-corrected and final archives')
for root in roots:
    for line in (root/'SHA256SUMS').read_text().splitlines():
        sha,name=line.split('  ',1)
        need(digest(root/name)==sha,name)
    print(root.name,json.loads((root/'native.json').read_bytes())['source'])
for name in ['probe.c','challenge.bin','pixels.py','ctl32/fixtures.json','ctl64/fixtures.json','ctl32/headers.log','ctl64/headers.log']:
    need(len({digest(root/name) for root in roots})==1,'input mismatch '+name)
def logic(root,name):
    source=json.loads((root/'native.json').read_bytes())['source']
    body=(root/name).read_text(encoding='utf-8-sig')
    need(body.count(source)==1,'source marker')
    return body.replace(source,'SOURCE')
for root in roots[:2]:
    need(logic(root,'acceptance.py')==logic(roots[-1],'verify.py'),'acceptance differs')
root=roots[-1]
sys.path.insert(0,str(root))
import pixels
for arch in ['ctl32','ctl64']:
    seed=(root/'challenge.bin').read_bytes()
    for tag,positions in [('run',[24,76]),('fresh',[70+seed[0]%13,18+seed[1]%12])]:
        frames=sorted((root/arch).glob(tag+'-qmp-*.png'))
        bars=[pixels.measurements(frame) for frame in frames]
        index=-1
        for position in positions:
            width=396*position//100
            expected=(143,192,(42,157,143),5,width)
            hits=[i for i in range(index+1,len(frames)) if expected in bars[i]]
            need(hits,(arch,tag,position,'expected exact 5-pixel height',width))
            index=hits[0]
            print(arch,frames[index].name,position,expected)
print('Unchanged test inputs and acceptance, final measured rectangles agree across both architectures.')

