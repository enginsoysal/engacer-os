from PIL import Image,ImageChops
from pathlib import Path
import hashlib
def need(test,msg):
    if not test:raise ValueError(msg)
def validate(folder,tag,sequence,seed,fresh,sizes):
    folder=Path(folder)
    fg=(176|(seed[fresh*8]%64),240,240)
    bg=(50,71,135)
    under=(16,16+seed[fresh*8+1]%16,32)
    base=Image.new('RGB',(412,215),under)
    frames=[]
    for i,rec in enumerate(sequence):
        p=folder/f'{tag}-qmp-{i:03}.png'
        need(p.name==rec['name'] and hashlib.sha256(p.read_bytes()).hexdigest()==rec['sha256'],'frame integrity')
        with Image.open(p) as im:frames.append(im.convert('RGB').crop((167,154,579,369)))
    def measured(im):
        expected=base.copy()
        signatures=[]
        area=[]
        for i,(w,h) in enumerate(sizes):
            x=21;y=6+36*i
            tile=im.crop((x,y,x+w,y+h))
            hist=tile.getcolors(100000)
            need(sum(n for n,v in hist if v==bg)>w*h//4,'no opaque background '+str(i))
            need(sum(n for n,v in hist if max(abs(x-y) for x,y in zip(v,fg))<28)>=10,'no ink')
            need(under not in set(tile.getdata()),'incomplete text cell '+str(i))
            ink=ImageChops.difference(tile,Image.new('RGB',(w,h),bg)).convert('L').point(lambda p:255 if p else 0)
            bounds=ink.getbbox()
            need(bounds and bounds[2]-bounds[0]>w*.70,'short glyphs')
            signatures.append(hashlib.sha256(ink.tobytes()).hexdigest())
            area.append(sum(1 for v in ink.getdata() if v))
            expected.paste(tile,(x,y))
        need(signatures[0]==signatures[3] and signatures[1]==signatures[2] and signatures[4]==signatures[5],'DC mismatch')
        need(area[1]>2*area[0],'missing visual scale')
        need(expected.tobytes()==im.tobytes(),'unexpected pixels outside measured cells')
        return signatures,area
    why=[]
    for i,first in enumerate(frames):
        if first.tobytes()!=base.tobytes():continue
        for j in range(i+1,len(frames)):
            try:sigs,areas=measured(frames[j])
            except ValueError as e:why.append(str(e));continue
            for y in [6+36*k for k in range(6)]+[0]:
                changed=frames[j].copy()
                changed.putpixel((21,y),under if y else fg)
                need(changed.tobytes()!=frames[j].tobytes(),'mutation must alter image')
                try:measured(changed)
                except ValueError:continue
                raise ValueError('accepted changed text cell')
            print(folder.name,tag,'QMP',i,j,'measured',sizes,'ink areas',areas,'7 pixel mutations rejected')
            return sigs
    raise ValueError('no matched text '+repr(why))

