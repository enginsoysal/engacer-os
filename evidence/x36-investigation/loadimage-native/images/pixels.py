from PIL import Image
from pathlib import Path
import hashlib
def need(test,msg):
    if not test:raise ValueError(msg)
def validate(folder,tag,sequence,seed,fresh):
    folder=Path(folder)
    frames=[]
    y=190+60+53*int(fresh)
    cells=((36,16,0),(120,16,1),(230,32,1),(304,32,1),(60,16,-1))
    def crop(p):
        with Image.open(p) as im:
            im=im.convert('RGB')
            return [list(im.crop((x+140,y-1,x+142+n,y+n+1)).getdata()) for x,n,_ in cells]
    for i,rec in enumerate(sequence):
        p=folder/f'{tag}-qmp-{i:03}.png'
        need(p.name==rec['name'] and hashlib.sha256(p.read_bytes()).hexdigest()==rec['sha256'],'frame integrity')
        frames.append(crop(p))
    def expect(base):
        total=clear=0
        result=[]
        for idx,(left,n,kind) in enumerate(cells):
            tile=base[idx][:]
            if kind!=-1:
                for r in range(n):
                    for c in range(n):
                        x=c*16//n;v=r*16//n
                        total+=1
                        if (x*3+v+kind)%5==0:
                            clear+=1
                            continue
                        value=seed[(7*x+11*v+43*kind)%128]
                        tile[(r+1)*(n+2)+c+1]=(34+x*8+kind*64,27+v*7,25+value%179)
            result.append(tile)
        return result,total,clear
    def locate(items):
        for i,bg in enumerate(items):
            if any(len(set(t))!=1 for t in bg) or bg[0][0]!=(42,157,143) or bg[2][0]==bg[0][0]:continue
            expected,n,clear=expect(bg)
            for j in range(i+1,len(items)):
                if items[j]==expected:return i,j,n,clear
        raise ValueError('no exact bitmap and scaled icons '+str([[len(set(t)) for t in f] for f in items])[:600])
    i,j,n,clear=locate(frames)
    after=crop(folder/(tag+'.png'))
    need(all(after[t]!=frames[j][t] for t in range(4)),'stale window after close')
    import copy
    for idx,offset in [(0,19),(1,20),(2,35),(3,35),(4,19),(0,0)]:
        wrong=copy.deepcopy(frames)
        for group in wrong:
            if group==frames[j]:group[idx][offset]=(1,2,3)
        try:locate(wrong)
        except ValueError:continue
        raise ValueError('accepted changed pixel')
    print(folder.name,tag,'QMP frames',i,j,'exact opaque',n-clear,'transparent',clear,'all borders and stale region unchanged, six pixel mutations rejected')

