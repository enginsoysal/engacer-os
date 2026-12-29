"""Replay precise 16x16 rectangles from guest screenshots with an independent byte model."""
from pathlib import Path
from PIL import Image
import hashlib

def check(ok,why):
    if not ok:raise ValueError(why)
def regions(path):
    with Image.open(path) as src:
        src=src.convert('RGB')
        result=[]
        for x,y in [(36,60),(255,96),(130,80)]:
            x+=141;y+=190
            area=src.crop((x,y,x+16,y+16))
            result.append(list(area.getdata()))
        return result

def expected(seed,second,slot,bg):
    tile=slot^int(second)
    pixels=[]
    for i in range(256):
        y,x=divmod(i,16)
        sample=seed[(7*y+3*x+23*tile+43*int(second))%128]
        if (x+3*y+2*tile)%5==0:
            pixels.append(bg[i])
        else:
            pixels.append((24+5*x+114*tile,50+6*y+48*int(second),32+sample%184))
    return pixels

def validate(folder,tag,sequence,seed,second):
    folder=Path(folder)
    images=[]
    for i,rec in enumerate(sequence):
        path=folder/(tag+'-qmp-'+str(i).zfill(3)+'.png')
        if rec['name']!=path.name or hashlib.sha256(path.read_bytes()).hexdigest()!=rec['sha256']:
            raise ValueError('frame provenance')
        images.append(regions(path))
    after=regions(folder/(tag+'.png'))
    for i,bg in enumerate(images):
        if not all(len(set(sample))==1 for sample in bg):continue
        if bg[0][0]!=(42,157,143) or bg[0][0]==bg[1][0]:continue
        painted=[expected(seed,second,k,bg[k]) for k in (0,1)]+[bg[2]]
        for j in range(i+1,len(images)):
            if images[j]!=painted:continue
            check(all(after[tile]!=painted[tile] for tile in range(2)),'persistent stale tiles')
            check([painted[1],painted[0],painted[2]]!=painted,'swapped')
            altered=bytearray(seed)
            altered[0]^=1
            check([expected(altered,second,k,bg[k]) for k in (0,1)]!=painted[:2],'wrong seed')
            clear=sum(x==y for tile in (0,1) for x,y in zip(painted[tile],bg[tile]))
            check(90<=clear<=110,'masked count')
            print(folder.name,tag,'QMP frames',i,j,'exact opaque pixels',512-clear,'preserved background',clear,'invalid-index region unchanged')
            return
    raise ValueError('missing exact image pair '+repr([(tuple((len(set(v)),v[0],v[1]) for v in sample)) for sample in images])[:1100])

