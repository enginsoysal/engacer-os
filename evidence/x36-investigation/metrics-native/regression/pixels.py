from PIL import Image,ImageChops
from pathlib import Path
from itertools import combinations
import hashlib
def need(ok,msg):
    if not ok:raise ValueError(msg)
def delta(a,b):
    diff=ImageChops.difference(a,b)
    return diff.getbbox(),sum(1 for c in diff.getdata() if any(c))
def valid(group):
    one,two,three,four=group
    if two.tobytes()!=four.tobytes():return None
    r,n=delta(one,two)
    if not r or not (24<=r[0]<r[2]<=324 and 35<=r[1]<r[3]<=71 and n>60):return None
    s,k=delta(two,three)
    if not s or not (24<=s[0]<s[2]<=60 and 108<=s[1]<s[3]<=148 and k>=6 and s[2]-s[0]>=3 and s[3]-s[1]>=3):return None
    for box in [(24,35,324,71),(24,108,264,148)]:
        lo,hi=one.crop(box).convert('L').getextrema()
        if hi-lo<55:return None
    return (r,n,s,k)
def validate(folder,tag,sequence):
    folder=Path(folder)
    images=[]
    box=(142,135,540,374)
    for i,rec in enumerate(sequence):
        p=folder/(tag+'-qmp-'+str(i).zfill(3)+'.png')
        need(rec['name']==p.name and rec['sha256']==hashlib.sha256(p.read_bytes()).hexdigest(),'frame provenance')
        with Image.open(p) as frame:images.append(frame.convert('RGB').crop(box))
    with Image.open(folder/(tag+'.png')) as frame:after=frame.convert('RGB').crop(box)
    for ix in combinations(range(len(images)),4):
        group=[images[i] for i in ix]
        result=valid(group)
        if not result:continue
        need(delta(after,group[3])[1]>2500,'parent and children remain')
        for index in (1,2,3):
            sample=group[:]
            sample[index]=group[index-1]
            need(not valid(sample),'accepted a stale control')
        print(folder.name,tag,'title and checkbox frames',ix,'areas and counts',result,'three stale images rejected')
        return
    raise ValueError(f'no valid visible text / check / uncheck sequence in {folder.name} {tag}: '+repr([delta(a,b) for a,b in zip(images,images[1:])])[:550])

