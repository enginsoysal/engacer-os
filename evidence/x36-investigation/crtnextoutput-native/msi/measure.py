from base import *
from pathlib import Path
import hashlib,json,time,sys,datetime
folder=w/sys.argv[1]
disk=Path((folder/'disk').read_text())
ref=json.loads((w/'expected.json').read_bytes())
seen={}
with disk.open('rb',buffering=0) as f:
 for i in range(170):
  try:
   gen,tree=h.catalog(f)
   hits={}
   for path,entry in tree.items():
    if entry[3]!=1:continue
    for name in ref:
     if path.lower().endswith('/'+name.lower()):
      hits[path]=name
      break
   fresh={}
   for path,name in hits.items():
    if path in seen:continue
    blob=h.read(f,tree[path])
    fresh[path]={'relative':name,'size':len(blob),'sha256':hashlib.sha256(blob).hexdigest()}
   if gen!=h.catalog(f)[0]:
    time.sleep(2);continue
   if fresh:
    rec={'utc':datetime.datetime.now(datetime.timezone.utc).isoformat(),'generation':gen,'files':fresh}
    with (folder/'samples.jsonl').open('a',encoding='utf8') as fp:fp.write(json.dumps(rec)+'\n')
    for path,info in fresh.items():
     if all(info[k]==v for k,v in ref[info['relative']].items()):seen[path]=info
    print(gen,len(hits),len(seen),list(fresh)[:1],flush=True)
   if len(seen)>=len(ref) or (folder/'guest.log').exists():break
  except (OSError,ValueError,AssertionError) as e:
   print(type(e).__name__,str(e)[:95],flush=True)
  time.sleep(8)
