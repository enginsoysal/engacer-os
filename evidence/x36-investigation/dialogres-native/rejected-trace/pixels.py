from PIL import Image,ImageChops
from pathlib import Path
import hashlib,copy
def need(ok,msg):
    if not ok:raise ValueError(msg)
def delta(a,b):
    return sum(1 for c in ImageChops.difference(a,b).getdata() if any(c))
def validate(folder,tag,sequence,actions):
    folder=Path(folder)
    frames=[]
    for i,rec in enumerate(sequence):
        p=folder/(tag+'-qmp-'+str(i).zfill(3)+'.png')
        need(rec['name']==p.name and rec['sha256']==hashlib.sha256(p.read_bytes()).hexdigest(),'frame provenance')
        with Image.open(p) as frame:frames.append(frame.convert('RGB').crop((165,167,465,339)))
    def verify(images,steps):
        need(len(steps)==2,'key count')
        last=-1
        for action,key in zip(steps,['end','ret']):
            i=action['before']
            need(last<i<len(images),'frame order')
            need(action['key']==key and action['reply']=={},'actual QMP key call')
            modal=sequence[i]['popup']
            need(modal and modal['class_name'].lower() in ('static','engacer.menu145'),'menu class')
            need(modal['area']==[22,20,300,172],'popup geometry '+repr(modal['area']))
            need(all(modal['handle'] in action['state'][key] for key in ('ui_focus144','ui_capture144')),'focus or capture absent')
            need(action['state']['second_title']=='Second updated','second title')
            need(action['state']['foreign_focus144']==[modal['parent']],'wrong foreground owner')
            need(action['state']['ui_foreground148']==[modal['parent']],'wrong foreground')
            need(action['state']['ui_foreground_pending148']==[0],'still pending')
            need(action['state']['ui_capture_owner144']==[modal['handle']],'wrong active capture')
            need(action['state']['second_handle']!=modal['parent'],'same window')
            first=next(n for n,rec in enumerate(sequence) if rec['popup'] and rec['title']=='Two')
            with Image.open(folder/sequence[first]['name']) as original,Image.open(folder/sequence[i]['name']) as changed:
                need(delta(original.crop((592,110,800,145)),changed.crop((592,110,800,145)))>45,'unchanged title')
            last=i
        j=steps[1]['after']
        need(j>last and sequence[j]['popup'] is None,'popup still present')
        need(max(delta(images[last],images[u]) for u in range(j,len(images)) if not sequence[u]['popup'])>800,'did not close')
        start,finish=[images[a['before']] for a in steps]
        def row(m,i):
            return m.crop((10,5+i*24,182,21+i*24))
        for im in [start,finish]:
            for n in (0,1,2,3,4,6):
                lo,hi=row(im,n).convert('L').getextrema()
                need(hi-lo>=40,'blank entry '+str(n))
            area=im.crop((180,124,277,144))
            need(len(area.getcolors(65536))>=2,'separator invisible')
        bands=[finish.getpixel((217,14+n*24)) for n in (0,1,2,3,4,6)]
        need(len(set(bands[:5]))==1 and bands[5]!=bands[0],'last not selected '+repr(bands))
        need(delta(row(start,6),row(finish,6))>1800,'no visible change on Close')
    verify(frames,actions)
    wrong=copy.deepcopy(actions)
    wrong[1]['key']='esc'
    stale=list(frames)
    stale[actions[1]['before']]=frames[actions[0]['before']]
    for fail,steps in [(stale,actions),(frames,wrong)]:
        try:verify(fail,steps)
        except ValueError:continue
        raise ValueError('accepted stale selection or wrong key')
    for field in ('foreign_focus144','ui_foreground148','ui_focus144','ui_capture144','ui_capture_owner144','ui_foreground_pending148'):
        moved=copy.deepcopy(actions)
        moved[0]['state'][field]=[moved[0]['state']['second_handle']]
        try:verify(frames,moved)
        except ValueError:continue
        raise ValueError('accepted false focus '+field)
    print(folder.name,tag,'six altered focus fields rejected','End Enter, visible Close, popup dismissed, stale frame and wrong key rejected')

