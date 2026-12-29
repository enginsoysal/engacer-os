from pathlib import Path
import tempfile,hashlib,json
from PIL import Image
import pixels
import verify
w=Path(__file__).parent
for key in ('pos32','pos64'):
    for stage in ('run','fresh'):
        seq=json.loads((w/key/'observation.json').read_bytes())[stage]['frames']
        pct,entries=verify.positions(stage=='fresh')
        x,y,width,height=entries[3]
        end=x+3+(width-6)*pct//100
        color=(42,157,143)
        for edge in ('inside','outside'):
            changed=0
            with tempfile.TemporaryDirectory() as tmp:
                folder=Path(tmp)/key
                folder.mkdir()
                altered=[]
                for rec in seq:
                    src=w/key/rec['name']
                    dst=folder/src.name
                    if hashlib.sha256(src.read_bytes()).hexdigest()!=rec['sha256']:raise ValueError(src)
                    with Image.open(src) as f:
                        im=f.convert('RGB')
                        if im.getpixel((end-1,y+55))==color and im.getpixel((end,y+55))!=color:
                            changed+=1
                            if edge=='inside':im.putpixel((end-1,y+55),(0,0,0))
                            else:im.putpixel((end,y+55),color)
                        im.save(dst)
                    altered.append(dict(rec,sha256=hashlib.sha256(dst.read_bytes()).hexdigest()))
                if changed<2:raise ValueError('missing resize or restored frame')
                try:pixels.validate(folder,stage,altered,(pct,entries))
                except ValueError as exc:
                    if 'not-solid' not in str(exc):raise
                    print('One actual boundary pixel removed/added rejected',key,stage,edge,changed)
                else:raise ValueError('one-pixel mutation accepted')

