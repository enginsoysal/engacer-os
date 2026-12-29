from PIL import Image
from pathlib import Path
import hashlib
def require(ok,msg):
    if not ok:raise ValueError(msg)
def classify(im):
    teal=(42,157,143)
    if im.size!=(64,64):return 'outside'
    points=[(x-24,y-24) for y in range(64) for x in range(64) if im.getpixel((x,y))!=teal]
    n=len(points)
    if not n:return 'hidden'
    if n>800:return 'outside'
    l,r=min(x for x,y in points),max(x for x,y in points)
    t,b=min(y for x,y in points),max(y for x,y in points)
    if l>=0 and t>=0 and r>=9 and b>=15 and n>=90:
        colors={im.getpixel((x+24,y+24)) for x,y in points}
        if (17,25,35) in colors and (244,248,252) in colors:return 'pointer'
    if not 30<=n<=200 or abs(l+r)>2 or abs(t+b)>2:return 'other'
    width,height=r-l+1,b-t+1
    if width==11 and height==18 and l==-6 and r==4:
        if sum(1 for x,y in points if abs(y)<5 and -2<=x<=0)>=18 and sum(1 for x,y in points if abs(y)<5 and x>1)==0:return 'text'
    if width==18 and height==8 and l==-9 and r==8:
        if sum(abs(y+0.5)<1 for x,y in points)==36:return 'WE'
    if width==8 and height==18 and t==-9 and b==8:
        if sum(abs(x+0.5)<1 for x,y in points)==36:return 'NS'
    if width==18 and height==18:
        if sum(x==y for x,y in points)>=16 and sum(x==-y-1 for x,y in points)<=4:return 'NWSE'
        if sum(x==-y-1 for x,y in points)>=16 and sum(x==y for x,y in points)<=4:return 'NESW'
    return 'other'
def validate(folder,tag,sequence,positions):
    folder=Path(folder)
    images=[]
    for i,rec in enumerate(sequence):
        p=folder/(tag+'-qmp-'+str(i).zfill(3)+'.png')
        require(rec['name']==p.name and rec['sha256']==hashlib.sha256(p.read_bytes()).hexdigest(),'frame provenance')
        with Image.open(p) as frame:
            images.append(frame.convert('RGB').crop((256,231,320,295)))
    def indices(ims):
        names=[classify(im) for im in ims]
        selected=[]
        offset=0
        for expected in positions:
            try:i=names.index(expected,offset)
            except ValueError:raise ValueError(f'{folder.name} {tag}: expected {expected} at index {offset} in {names}')
            offset=i+1
            selected.append(i)
        return selected
    chosen=indices(images)
    require(images[chosen[0]].tobytes()==images[chosen[-1]].tobytes(),'pointer restoration')
    for pos in positions[1:]:
        altered=[Image.new('RGB',(64,64),(255,255,255)) if classify(im)==pos else im for im in images]
        try:indices(altered)
        except ValueError:pass
        else:raise ValueError('accepted erased '+pos)
    print(folder.name,tag,positions,'frames',chosen,'7 erased shapes rejected')

