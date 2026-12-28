from base import *
import sys,json,time,zlib,hashlib
if not __debug__:raise RuntimeError('No -O')
w=Path(__file__).parent
def read(f,t):
 pos,n,crc,k=t
 f.seek(pos)
 hsh=hashlib.sha256()
 value=0
 while n:
  data=f.read(min(n,1024*1024))
  if not data:return
  hsh.update(data)
  value=zlib.crc32(data,value)
  n-=len(data)
 if value!=crc:return
 return hsh.hexdigest()
for name in ('firefox','thunderbird'):
 disk=Path((Path('../dev36')/('dty'+name)/'disk').read_text()).resolve()
 assert disk.is_relative_to((w/'scratch').resolve()) and disk.name=='owned.img'
 for i in range(3):
    with disk.open('rb') as f:
        gen,tree=h.catalog(f)
        rows=[(v[1],p) for p,v in tree.items() if v[3]==1 and '/.Engacer/Temp/' in p and v[1]]
        if not rows:print(name,gen,'no complete payload yet');break
        n,path=max(rows)
        print(name,len(rows),sum(x[0] for x in rows),path.split('/')[-1],n,gen)
        if n<128*1024*1024 or any([n]==[json.loads(f.read_bytes())['files'].get(path,[None])[0]] for f in w.glob(name+'-transient-*.json')):break
        digest=read(f,tree[path])
        end,again=h.catalog(f)
        if not digest or path not in again or again[path]!=tree[path]:continue
        if read(f,again[path])!=digest:continue
        last,final=h.catalog(f)
        if path not in final or final[path]!=tree[path]:continue
    print(name,'stable',path.split('/')[-1],n,digest)
    (w/(name+'-transient-'+str(gen)+'.json')).write_text(json.dumps(dict(generations=[gen,end,last],files={path:[n,digest]}),indent=2))
    break

