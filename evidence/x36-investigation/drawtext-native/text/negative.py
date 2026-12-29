from pathlib import Path
import json,pixels,struct
w=Path(__file__).parent
seed=(w/'challenge.bin').read_bytes()
snapshots={}
for key in ['txt32','txt64']:
    d=w/key
    x=json.loads((d/'observation.json').read_bytes())
    ink=[]
    for stage,file in [('run','report.bin'),('fresh','restart.bin')]:
        fresh=stage=='fresh'
        width,height=struct.unpack_from('<II',(d/file).read_bytes(),136)
        frame=pixels.validate(d,stage,x[stage]['frames'],seed,fresh,width,height)
        if stage in snapshots and snapshots[stage]!=frame.tobytes():raise ValueError('ABI mismatch')
        snapshots[stage]=frame.tobytes()
        fg,under,bk=pixels.colors(seed,fresh)
        ref=frame.crop((23,11,23+width,11+height))
        ink.append((ref.size,[v!=under for v in ref.getdata()]))
        for pos,color in [((23+width//2,135),fg),((61+(280-width)//2,82+(40-height)//2),(255,0,0)),((23,48),under)]:
            altered=frame.copy();altered.putpixel(pos,color)
            try:pixels.verify(altered,seed,fresh,width,height)
            except ValueError:continue
            raise ValueError(f'accepted mutation {key} {stage} {pos}')
        print(key,stage,'clip boundary, centered text and opaque background mutations rejected')
    if ink[0]==ink[1]:raise ValueError('unchanged glyph mask after changing input')


