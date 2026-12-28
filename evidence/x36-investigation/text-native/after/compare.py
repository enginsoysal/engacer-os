from pathlib import Path
import sys,json,hashlib,struct
def need(test,why):
    if not test:raise ValueError(why)
d=Path(__file__).parent
before=Path(sys.argv[1])
def read(root,n):return json.loads((root/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
for n in ('probe.c','reference.json','challenge.bin','vectors.json'):
    need((d/n).read_bytes()==(before/n).read_bytes(),n)
need(read(before,'native.json')['source'].startswith('f9dfa273'),'earlier version')
need(read(d,'native.json')['source'].startswith('743cc997'),'later version')
vectors=read(d,'vectors.json')
for key in ('text32','text64'):
    need(read(before,key+'/fixtures.json')==read(d,key+'/fixtures.json'),'MSI, PE or challenge changed')
    old=(before/key/'report.bin').read_bytes()
    new=(d/key/'report.bin').read_bytes()
    print(key,'before',sha(old),'after',sha(new))
    need(old[:12]==new[:12] and len(old)==len(new)==12+92*len(vectors),'run headers')
    changed=[]
    for i,x in enumerate(vectors):
        j=12+i*92
        a,b=old[j:j+92],new[j:j+92]
        if a==b:continue
        need(a[:8]==b[:8] and a[12:]==b[12:],'other bytes changed')
        need(struct.unpack_from('<iII',a)==(0,122,0x5c563213),'old status')
        need(struct.unpack_from('<I',b,8)[0]==read(d,'reference.json')['values'][i][2],'new flag')
        changed.append(x['name'])
    need(changed==([] if key=='text64' else ['wc-cp1252-nul-short','wc-cp1252-explicit-short','wc-cp1252-inner-short','wc-cp1252-substitute-short']),'unexpected changes')
    print('Changed flags',changed)

