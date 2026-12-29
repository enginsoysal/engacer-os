from PIL import Image,ImageChops
from pathlib import Path
import hashlib,copy

def need(ok,msg):
    if not ok:raise ValueError(msg)
def delta(a,b):
    return sum(1 for c in ImageChops.difference(a,b).getdata() if any(c))
def validate(folder,tag,sequence,seed,fresh,actions):
    folder=Path(folder)
    frames=[]
    for i,rec in enumerate(sequence):
        p=folder/(tag+'-qmp-'+str(i).zfill(3)+'.png')
        need(rec['name']==p.name and rec['sha256']==hashlib.sha256(p.read_bytes()).hexdigest(),'frame provenance')
        with Image.open(p) as frame:frames.append(frame.convert('RGB'))
    def digits(off):
        k=off+12*fresh
        return ''.join(str(v%10) for v in seed[k:k+3])
    title1='Trial '+digits(0)
    title2='Closure '+digits(3)
    def verify(images,steps):
        need(len(steps)==3,'key count')
        titles=[];content=[];indexes=[]
        last=-1
        for action,key,title in zip(steps,['ret','esc','ret'],[title1,title1,title2]):
            i=action['before'];j=action['after']
            need(last<i<j<len(images),'frame order')
            need(action['key']==key and action['reply']=={},'actual QMP key call')
            modal=sequence[i]['modal']
            need(modal and modal['class_name']=='#32770' and modal['title']==title,'caption or class')
            need(sequence[j]['modal'] is None,'dialog still present')
            x,y,width,height=modal['area']
            need(x>=0 and y>=0 and x+width<=images[i].width and y+height<=images[i].height and width>250 and height>=180,'bounds')
            box=(x,y,x+width,y+height)
            old=images[i].crop(box)
            difference=max(delta(old,images[u].crop(box)) for u in range(j,len(images)) if not sequence[u]['modal'])
            need(difference>1000,'no visual dismissal')
            a=old.crop((8,3,width-118,37))
            b=old.crop((6,45,width-10,height//2))
            need(all(im.convert('L').getextrema()[1]-im.convert('L').getextrema()[0]>=48 for im in [a,b]),'blank title or body')
            titles.append(a);content.append(b);indexes.append((i,j))
            last=j
        t1=delta(titles[0],titles[1]);t2=delta(titles[1],titles[2])
        b1=delta(content[0],content[1]);b2=delta(content[1],content[2])
        need(t1==0 and t2>50 and b1>50 and b2==0,'independent title/body changes '+repr((t1,t2,b1,b2)))
        return indexes,t2,b1
    summary=verify(frames,actions)
    wrong=copy.deepcopy(actions)
    wrong[1]['key']='ret'
    for fail,steps in [(1,actions),(2,actions),(None,wrong)]:
        altered=list(frames)
        if fail is not None:altered[steps[fail]['before']]=frames[steps[fail-1]['before']]
        try:verify(altered,steps)
        except ValueError:continue
        raise ValueError('accepted replayed image or key')
    print(folder.name,tag,'QMP frames and title/body deltas',summary,'two replayed frames and wrong key rejected')

