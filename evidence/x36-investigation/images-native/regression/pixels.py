"""Independent raster checks from unmodified QMP screendump frames."""
from PIL import Image
from itertools import groupby
from pathlib import Path
import hashlib

def measurements(path):
    with Image.open(path) as src:
        src=src.convert('RGB')
        x0,y0=75,95
        image=src.crop((x0,y0,640,335))
        points={}
        for y in range(image.height):
            x=x0
            for color,pixels in groupby(image.crop((0,y,image.width,y+1)).getdata()):
                count=sum(1 for _ in pixels)
                if 100<=x<=225 and 55<=count<=346 and max(color)-min(color)>25:
                    points.setdefault((x,color,count),[]).append(y+y0)
                x+=count
        result=[]
        for (x,color,width),ys in points.items():
            for _,rows in groupby(enumerate(ys),lambda pair:pair[0]-pair[1]):
                span=[p[1] for p in rows]
                if len(span)>=5:result.append((x,span[0],color,len(span),width))
        return result

def pair(first,second,expected):
    a,b=expected
    for p in first:
        for q in second:
            if p[:-1]!=q[:-1]:continue
            if any(abs(p[-1]-(a*w//100))<=1 and abs(q[-1]-(b*w//100))<=1 for w in range(365,401)):
                return p,q
    return None

def validate(folder,tag,sequence,positions):
    folder=Path(folder)
    images=[]
    for i,rec in enumerate(sequence):
        path=folder/(tag+'-qmp-'+str(i).zfill(3)+'.png')
        if rec['name']!=path.name or hashlib.sha256(path.read_bytes()).hexdigest()!=rec['sha256']:
            raise ValueError('frame provenance')
        images.append(measurements(path))
    after=measurements(folder/(tag+'.png'))
    for i,first in enumerate(images):
        for j in range(i+1,len(images)):
            found=pair(first,images[j],positions)
            if not found:continue
            p,q=found
            if p in after or q in after:raise ValueError('progress bar persists after window destruction')
            if pair([p],[p],positions) or pair([q],[p],positions):raise ValueError('stale or swapped pixels accepted')
            print(folder.name,tag,'QMP frames',i,j,'positions',positions,'left,top,rgb,height,width',p,q)
            return
    raise ValueError('no matching QMP progress bar '+repr((positions,images))[:1200])

