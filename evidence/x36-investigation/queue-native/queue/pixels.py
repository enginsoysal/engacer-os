from PIL import Image,ImageChops
from pathlib import Path
import hashlib
def require(ok,msg):
    if not ok:raise ValueError(msg)
def bar(im,percent):
    x=408*percent//100
    c=(42,157,143)
    if im.crop((2,2,x+2,213)).getcolors(1)!=[(x*211,c)]:return False
    if sum(n for n,v in im.getcolors(412*215) if v==c)!=x*211:return False
    return True
def validate(folder,tag,sequence,positions,packed):
    folder=Path(folder)
    x,y=packed&65535,packed>>16
    images=[]
    for i,rec in enumerate(sequence):
        p=folder/(tag+'-qmp-'+str(i).zfill(3)+'.png')
        require(rec['name']==p.name and rec['sha256']==hashlib.sha256(p.read_bytes()).hexdigest(),'frame provenance')
        with Image.open(p) as frame:
            require(0<x<frame.width and 0<y<frame.height,'point outside screen')
            images.append(frame.convert('RGB').crop((167,154,579,369)))
    a,b=positions
    for i,im in enumerate(images):
        if not bar(im,a):continue
        for j in range(i+1,len(images)):
            if not bar(images[j],b):continue
            delta=ImageChops.difference(im,images[j])
            require(delta.getbbox()==(2+min(a,b)*408//100,2,2+max(a,b)*408//100,213),'pixel transition')
            with Image.open(folder/(tag+'.png')) as after:
                gone=after.convert('RGB').crop((167,154,579,369))
                require(not bar(gone,a) and not bar(gone,b),'destroyed bar remained')
            for target,percent in [(im,a),(images[j],b)]:
                broken=target.copy()
                broken.putpixel((408*percent//100+1,212),(1,2,3))
                require(not bar(broken,percent),'missed altered last pixel')
            print(folder.name,tag,'before/after dispatch positions',positions,'frames',i,j,'message point',(x,y),'two pixel mutations rejected')
            return
    raise ValueError(f'no ordered progress pair {a,b} for {folder.name} {tag}')

