from PIL import Image,ImageChops
from pathlib import Path
import hashlib

def check(ok,why):
    if not ok:raise ValueError(why)
def capture(folder,rec,tag,i):
    path=folder/(tag+'-qmp-'+str(i).zfill(3)+'.png')
    check(rec['name']==path.name and rec['sha256']==hashlib.sha256(path.read_bytes()).hexdigest(),'frame provenance')
    with Image.open(path) as src:return src.convert('RGB')
def rectangle(img,x,y,width,height,percent):
    # The compositor has one-pixel side and bottom borders and a forty-pixel title.
    x1=x+3;y1=y+42
    w=(width-6)*percent//100;h=height-45
    color=(42,157,143)
    if img.crop((x1,y1,x1+w,y1+h)).getcolors(1)!=[(w*h,color)]:return False
    edges=[(x1-1,y1,x1,y1+h),(x1+w,y1,x1+w+1,y1+h),(x1,y1-1,x1+w,y1),(x1,y1+h,x1+w,y1+h+1)]
    return not any(color in set(img.crop(box).getdata()) for box in edges)
def validate(folder,tag,sequence,geometry):
    folder=Path(folder)
    x,y,width,height=geometry
    frames=[capture(folder,rec,tag,i) for i,rec in enumerate(sequence)]
    candidates=[(i,img.crop((x+15,y+6,x+width-100,y+34))) for i,img in enumerate(frames) if rectangle(img,x,y,width,height,37)]
    with Image.open(folder/(tag+'.png')) as after:
        check(not rectangle(after.convert('RGB'),x,y,width,height,37),'window still drawn')
    for i,first in candidates:
        for j,second in candidates:
            if j<=i:continue
            difference=ImageChops.difference(first,second).convert('L')
            if difference.getbbox() is None or sum(v>15 for v in difference.getdata())<120 or difference.getbbox()[2]<100:continue
            for k,restored in candidates:
                if k<=j or first.tobytes()!=restored.tobytes():continue
                print(folder.name,tag,'title transition frames',i,j,k,'changed',sum(v>15 for v in difference.getdata()),'exact fill rectangle',x+3,y+42,(width-6)*37//100,height-45)
                return
    raise ValueError('missing exact rectangle or title change and restoration '+str((geometry,[i for i,_ in candidates])))

