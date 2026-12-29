"""Revised geometric oracle fixed before the first run on the adjusted client layout."""
from PIL import Image
from pathlib import Path
import hashlib
def rectangle(image,p):
    x,y=143,192
    width={24:94,76:299,80:315,23:90}[p]
    color=(42,157,143)
    if image.crop((x,y,x+width,y+3)).getcolors(1)!=[(3*width,color)]:return False
    borders=[(x-1,y,x,y+3),(x+width,y,x+width+1,y+3),(x,y-1,x+width,y),(x,y+3,x+width,y+4)]
    return not any(color in set(image.crop(box).getdata()) for box in borders)
def validate(folder,tag,sequence,positions):
    folder=Path(folder)
    hits=[]
    for i,rec in enumerate(sequence):
        path=folder/(tag+'-qmp-'+str(i).zfill(3)+'.png')
        if rec['name']!=path.name or hashlib.sha256(path.read_bytes()).hexdigest()!=rec['sha256']:raise ValueError('frame provenance')
        with Image.open(path) as src:
            img=src.convert('RGB')
            if len(hits)<2 and rectangle(img,positions[len(hits)]):hits.append(i)
    if len(hits)!=2:raise ValueError('missing exact small-window rectangles '+repr((positions,hits)))
    with Image.open(folder/(tag+'.png')) as src:
        if any(rectangle(src.convert('RGB'),p) for p in positions):raise ValueError('stale frame')
    print(folder.name,tag,'frames',hits,'positions',positions,'widths',[394*p//100 for p in positions],'height 3')

