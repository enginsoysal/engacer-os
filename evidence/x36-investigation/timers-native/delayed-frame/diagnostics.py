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
        with Image.open(p) as frame:frames.append(frame.convert('RGB'))
    def verify(images,steps):
        need(len(steps)==2,'key count')
        modeless=[i for i,f in enumerate(sequence[:steps[0]['before']]) if f['modal'] and f['modal']['owner_enabled']==1]
        need(modeless,'missing modeless')
        indices=[modeless[-1]]
        prev=indices[0]
        for action,key in zip(steps,['ret','esc']):
            i,j=action['before'],action['after']
            need(prev<i<j<len(images),'frame order')
            need(action['key']==key and action['reply']=={},'actual QMP key call')
            need(sequence[i]['modal'] and sequence[i]['modal']['owner_enabled']==0 and sequence[j]['modal'] is None,'modality')
            indices.append(i);prev=j
        labels=[]
        for i in indices:
            box=sequence[i]['modal']
            need(box['title']=='Native resource' and box['class_name']=='#32770','resource title')
            x,y,width,height=box['area']
            need((width-2)%50==0 and (height-41)%14==0 and x*50==(width-2)*28 and y==(height-41)*70//112,'DLU geometry')
            need(width>250 and height>=210 and x>0 and y>0,'client geometry')
            im=images[i].crop((x+1,y+40,x+width-1,y+height-1))
            ww,hh=im.size
            for u,v,dx,dy in [(12,10,165,18),(16,70,66,21),(106,70,66,21)]:
                region=im.crop((u*ww//200+5,v*hh//112+4,(u+dx)*ww//200-5,(v+dy)*hh//112-4))
                lo,hi=region.convert('L').getextrema()
                need(hi-lo>=40,'empty resource control '+str((i,u,v)))
                if u==12:labels.append(region)
            j=next(j for j in range(i+1,len(images)) if not sequence[j]['modal'])
            last=j+1 if j+1<len(sequence) and not sequence[j+1]['modal'] else j
            changes=[delta(images[i].crop((x,y,x+width,y+height)),images[n].crop((x,y,x+width,y+height))) for n in range(j,last+1)]
            need(max(changes)>800,'did not close')
            if changes[0]<=800:print('one-frame repaint lag',folder.name,tag,'first absent',j,'changed pixels',changes)
        need(len({sequence[i]['modal']['handle'] for i in indices})==3,'distinct dialog handles')
        need(all(delta(labels[i],labels[i+1])>5 for i in (0,1)),'label unchanged')
        return indices
    chosen=verify(frames,actions)
    wrong=copy.deepcopy(actions)
    wrong[1]['key']='ret'
    stale=list(frames)
    stale[chosen[2]]=frames[chosen[1]]
    for fail,steps in [(stale,actions),(frames,wrong)]:
        try:verify(fail,steps)
        except ValueError:continue
        raise ValueError('accepted stale label or wrong key')
    for i in chosen:
        j=next(j for j in range(i+1,len(frames)) if not sequence[j]['modal'])
        last=j+1 if j+1<len(frames) and not sequence[j+1]['modal'] else j
        stuck=list(frames)
        for n in range(j,last+1):stuck[n]=frames[i]
        try:verify(stuck,actions)
        except ValueError as exc:
            if str(exc)!='did not close':raise
        else:raise ValueError('accepted stuck dialog')
    print(folder.name,tag,'three stuck-dialog controls rejected','RT_DIALOG modeless and modal frames',chosen,'Enter, Escape and changed labels; stale and wrong key rejected')

