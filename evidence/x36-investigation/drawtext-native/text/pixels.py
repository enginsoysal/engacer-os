from PIL import Image,ImageChops
from pathlib import Path
import hashlib

def check(ok,why):
    if not ok:raise ValueError(why)
def capture(folder,rec,tag,i):
    path=folder/(tag+'-qmp-'+str(i).zfill(3)+'.png')
    check(rec['name']==path.name and rec['sha256']==hashlib.sha256(path.read_bytes()).hexdigest(),'frame provenance')
    with Image.open(path) as src:return src.convert('RGB').crop((167,154,579,369))
def colors(seed,fresh):
    a,b=seed[fresh*8:fresh*8+2]
    return (176|(a%64),240,240),(16,16+b%16,32),(50,71,135)
def verify(image,seed,fresh,w,h):
    fg,under,bk=colors(seed,fresh)
    def row(x,y):return image.crop((x,y,x+w,y+h))
    ref=row(23,11)
    opaque=row(23,48)
    center=row(61+(280-w)//2,82+(40-h)//2)
    plain=row(23,177)
    base=Image.new('RGB',(412,215),under)
    clip=ref.crop((0,0,w//2,h//2))
    check(ref.tobytes()==center.tobytes(),'center align or accelerator')
    check(ImageChops.difference(ref,plain).getbbox(),'acute accent missing')
    check(ImageChops.difference(clip,Image.new('RGB',clip.size,under)).getbbox(),'clip empty')
    for tile,background in [(ref,under),(opaque,bk),(plain,under)]:
        hist=tile.getcolors(100000)
        check(sum(n for n,v in hist if v==background)>w*h//4,'background')
        check(sum(n for n,v in hist if max(abs(x-y) for x,y in zip(v,fg))<28)>=10,'ink')
    check(all((p==under)==(q==bk) for p,q in zip(ref.getdata(),opaque.getdata())),'opaque letter shapes')
    for pos,tile in [((23,11),ref),((23,48),opaque),((61+(280-w)//2,82+(40-h)//2),ref),((23,135),clip),((23,177),plain)]:base.paste(tile,pos)
    check(base.tobytes()==image.tobytes(),'partial glyph clipping or outside pixels')
    return hashlib.sha256(ref.tobytes()).hexdigest()
def validate(folder,tag,sequence,seed,fresh,w,h):
    folder=Path(folder)
    frames=[capture(folder,rec,tag,i) for i,rec in enumerate(sequence)]
    base=Image.new('RGB',(412,215),colors(seed,fresh)[1])
    why=[]
    for i,first in enumerate(frames):
        if first.tobytes()!=base.tobytes():continue
        for j in range(i+1,len(frames)):
            try:digest=verify(frames[j],seed,fresh,w,h)
            except ValueError as exc:
                why.append(str(exc))
                continue
            print(folder.name,tag,'baseline/text',i,j,'extent',w,h,'letters',digest)
            return frames[j]
    raise ValueError(f'no valid baseline and text {folder} {tag} {why}')

