from PIL import Image,ImageChops
from pathlib import Path
import hashlib
def require(ok,msg):
    if not ok:raise ValueError(msg)
def validate(folder,tag,sequence,positions):
    folder=Path(folder)
    teal=42,157,143
    roi=(142,147,554,361)
    targets=[(145,149,145+406*positions[k]//100,358) for k in (1,2,1,2,0)]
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
    def require_focus(measured):
        off=0
        for target in targets:
            require(target in measured[off:],f'{folder.name} {tag} missing {target} in {measured}')
            off=measured.index(target,off)+1
    require_focus(measured)
    for target in set(targets):
        broken=[(t[0],t[1],t[2]+1,t[3]) if t==target else t for t in measured]
        try:require_focus(broken)
        except ValueError:pass
        else:raise ValueError('accepted false foreground region')
    print(folder.name,tag,positions,'visible popups 1,2,1,2 followed by unobscured owner confirmed; three one-pixel width mutations rejected')
