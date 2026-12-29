from PIL import Image,ImageChops
from pathlib import Path
import hashlib
def require(ok,msg):
    if not ok:raise ValueError(msg)
def validate(folder,tag,sequence,positions):
    folder=Path(folder)
    pct,items=positions
    teal=42,157,143
    roi=(140,140,1100,620)
    def rect(q):
        x,y,w,h=q
        return x+3,y+42,x+3+(w-6)*pct//100,y+h-3
    targets=list(map(rect,items[:4]))+[None,rect(items[-1])]
    def capture(frame):
        im=frame.convert('RGB').crop(roi)
        a,b,c=ImageChops.difference(im,Image.new('RGB',im.size,teal)).split()
        mask=ImageChops.lighter(a,ImageChops.lighter(b,c)).point(lambda n:int(n==0)*255)
        box=mask.getbbox()
        if box is None:return None
        l,t,r,b=box
        if mask.histogram()[255]!=(r-l)*(b-t):return 'not-solid'
        return l+roi[0],t+roi[1],r+roi[0],b+roi[1]
    measured=[]
    for i,rec in enumerate(sequence):
        p=folder/(tag+'-qmp-'+str(i).zfill(3)+'.png')
        require(rec['name']==p.name and rec['sha256']==hashlib.sha256(p.read_bytes()).hexdigest(),'frame provenance')
        with Image.open(p) as frame:measured.append(capture(frame))
    def indices(vals):
        chosen=[]
        offset=0
        for expected in targets:
            try:i=vals.index(expected,offset)
            except ValueError:raise ValueError(f'{folder.name} {tag}: expected {expected} at {offset} in {vals}')
            offset=i+1
            chosen.append(i)
        return chosen
    picks=indices(measured)
    for position in targets[:5]:
        changed=[('not-solid' if p is None else (p[0],p[1],p[2]+1,p[3])) if p==position else p for p in measured]
        try:indices(changed)
        except ValueError:pass
        else:raise ValueError('accepted wrong rectangle')
    print(folder.name,tag,'measured QMP bounds',targets,'frames',picks,'4 one-pixel errors and missing hide rejected')

