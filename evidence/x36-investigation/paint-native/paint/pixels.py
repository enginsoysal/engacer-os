from PIL import Image,ImageChops
from pathlib import Path
import hashlib

def check(ok,why):
    if not ok:raise ValueError(why)
def capture(folder,rec,tag,i):
    path=folder/(tag+'-qmp-'+str(i).zfill(3)+'.png')
    check(rec['name']==path.name and rec['sha256']==hashlib.sha256(path.read_bytes()).hexdigest(),'frame provenance')
    with Image.open(path) as src:return src.convert('RGB').crop((167,154,579,369))
def single(image,color):
    return image.getcolors(1)==[(image.width*image.height,color)]
def validate(folder,tag,sequence,seed,fresh):
    folder=Path(folder)
    frames=[capture(folder,rec,tag,i) for i,rec in enumerate(sequence)]
    a,b,c,d,e,f,g=seed[fresh*8:fresh*8+7]
    first=(176,a,16+b%16)
    nextcolor=(16,c,176+d%16)
    y=25+e%41
    bottom=y+38+f%45
    right=195+g%100
    rect=(0,y,right,bottom)
    for i,base in enumerate(frames):
        if not single(base,first):continue
        for j in range(i+1,len(frames)):
            delta=ImageChops.difference(base,frames[j])
            if delta.getbbox()!=rect or not single(frames[j].crop(rect),nextcolor):continue
            for k in range(j+1,len(frames)):
                # W=412, H=215, padding 2 on every edge and floor(408*.52)=212.
                paint=frames[k]
                if not single(paint.crop((2,2,214,213)),(42,157,143)):continue
                if any(paint.getpixel(p)==(42,157,143) for p in [(1,2),(214,2),(2,1),(2,213)]):continue
                check(rect!=(0,0,412,215) and nextcolor!=first,'degenerate')
                print(folder.name,tag,'QMP frames',i,j,k,'colors',first,nextcolor,'exact damage',rect,'changed pixels',right*(bottom-y),'full WM_PAINT progress')
                return
    raise ValueError('missing exact full, clipped or WM_PAINT region '+repr((first,nextcolor,rect,[q.getcolors(9) for q in frames]))[:1050])

