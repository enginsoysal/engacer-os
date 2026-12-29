"""Counterfactual replay. Use copies in memory only, never change the archive."""
from pathlib import Path
import json,pixels
w=Path(__file__).parent
seed=(w/'challenge.bin').read_bytes()
original=pixels.capture
for name in ('pnt32','pnt64'):
    folder=w/name
    data=json.loads((folder/'observation.json').read_bytes())
    for second,stage in enumerate(('run','fresh')):
        k=8*second
        top=25+seed[k+4]%41
        right=195+seed[k+6]%100
        expected=(16,seed[k+2],176+seed[k+3]%16)
        for x in (right-1,right):
            def perturb(*args):
                image=original(*args)
                if image.getpixel((1,top))==expected:
                    r,g,b=image.getpixel((x,top))
                    image.putpixel((x,top),(r^1,g,b))
                return image
            pixels.capture=perturb
            try:pixels.validate(folder,stage,data[stage]['frames'],seed,second)
            except ValueError as exc:
                if not str(exc).startswith('missing exact full'):raise
            else:raise ValueError((name,stage,x,'accepted changed pixel'))
            finally:pixels.capture=original
        print(name,stage,'one altered pixel inside and one directly outside boundary each rejected')

