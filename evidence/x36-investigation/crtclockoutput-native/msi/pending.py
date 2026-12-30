from base import *
import time,hashlib,datetime
folder=w/'first'
ref=json.loads((w/'expected.json').read_bytes())
last={}
with Path((folder/'disk').read_text()).open('rb',buffering=0) as f:
 for i in range(900):
  try:
   gen,tree=h.catalog(f)
   add={}
   for path,e in tree.items():
    if '/.Engacer/Setup/' not in path or '.pending/Drive/' not in path or e[3]!=1:continue
    if path in last and last[path].get('match'):continue
    b=h.read(f,e)
    val=dict(size=len(b),sha256=hashlib.sha256(b).hexdigest())
    val['match']=next((k for k,v in ref.items() if v==val),None)
    if last.get(path)!=val:add[path]=val
   if add and gen==h.catalog(f)[0]:
    with (folder/'pending.jsonl').open('a',encoding='utf8') as fp:fp.write(json.dumps(dict(generation=gen,utc=datetime.datetime.now(datetime.timezone.utc).isoformat(),files=add))+'\n')
    last.update(add);print(gen,len(last),sum(bool(v['match']) for v in last.values()),flush=True)
   if (folder/'guest.log').exists():break
  except (OSError,ValueError,AssertionError) as e:print(type(e).__name__,flush=True)
  time.sleep(3)
