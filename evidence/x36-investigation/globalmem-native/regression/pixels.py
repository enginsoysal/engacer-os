from PIL import Image,ImageChops
from pathlib import Path
import hashlib,copy
def need(ok,msg):
    if not ok:raise ValueError(msg)
def delta(a,b):
    return sum(1 for c in ImageChops.difference(a,b).getdata() if any(c))
def compare(captures):
    a,b=captures
    changed=[delta(a.crop((10,5+24*i,182,21+24*i)),b.crop((10,5+24*i,182,21+24*i))) for i in range(4)]
    need(changed[0]>5 and changed[1:3]==[0,0] and changed[3]>5,'changing two labels '+repr(changed))
    print('independent label pixel changes',changed)
def validate(folder,tag,sequence,actions):
    folder=Path(folder)
    frames=[]
    for i,rec in enumerate(sequence):
        p=folder/(tag+'-qmp-'+str(i).zfill(3)+'.png')
        need(rec['name']==p.name and rec['sha256']==hashlib.sha256(p.read_bytes()).hexdigest(),'frame provenance')
        with Image.open(p) as frame:frames.append(frame.convert('RGB').crop((165,167,465,267)))
    def verify(images,steps):
        need(len(steps)==4,'key count')
        last=-1
        for action,key in zip(steps,['home','down','ret','esc']):
            i=action['before']
            need(last<=i<len(images),'frame order')
            need(action['key']==key and action['reply']=={},'actual QMP key call')
            modal=sequence[i]['popup']
            need(modal and modal['class_name'].lower() in ('static','engacer.menu145'),'menu class')
            need(modal['area']==[23,32,300,100],'popup geometry '+repr(modal['area']))
            last=i
            if key in ['ret','esc']:
                j=action['after']
                need(j>i and sequence[j]['popup'] is None,'popup still present')
                need(max(delta(images[i],images[u]) for u in range(j,len(images)) if not sequence[u]['popup'])>800,'did not close')
                last=j
        start,first,last,cancel=[images[a['before']] for a in steps]
        def row(m,i):
            return m.crop((10,5+i*24,182,21+i*24))
        for im in [start,first,last,cancel]:
            for n in (0,1,3):
                lo,hi=row(im,n).convert('L').getextrema()
                need(hi-lo>=44,'blank entry')
            area=im.crop((180,52,277,72))
            need(len(area.getcolors(65536))>=2,'separator invisible')
        def bands(m):return [m.getpixel((217,14+n*24)) for n in range(4)]
        b,c=bands(first),bands(last)
        need(b[0]==c[3]!=b[3]==c[0] and b[1]==c[1]==b[3],f'no skip {b!r} {c!r}')
        diff=ImageChops.difference(first,last)
        need(not diff.crop((5,29,295,72)).getbbox(),'disabled row or separator changed')
        need(delta(first,last)>9000,'no visible selection change')
        return first
    selected=verify(frames,actions)
    wrong=copy.deepcopy(actions)
    wrong[3]['key']='ret'
    stale=list(frames)
    stale[actions[2]['before']]=frames[actions[1]['before']]
    for fail,steps in [(stale,actions),(frames,wrong)]:
        try:verify(fail,steps)
        except ValueError:continue
        raise ValueError('accepted stale selection or wrong key')
    print(folder.name,tag,'QMP frames',[(a['key'],a['before'],a.get('after')) for a in actions],'replayed selection and wrong key rejected')
    return selected

