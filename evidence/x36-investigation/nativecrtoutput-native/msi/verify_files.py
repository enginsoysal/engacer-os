"""Verify independent reads of the extracted setup tree. No installation verdict."""
import json,hashlib
from pathlib import Path
w=Path(__file__).parent
def check(ok,why):
 if not ok: raise ValueError(why)
ref=json.loads((w/'expected.json').read_bytes())
rows=[json.loads(line) for line in (w/'samples.jsonl').read_text('utf8').splitlines()]
def verify(rows,reference):
 check(len(reference)==76,'archive count')
 matched=set()
 last=0;prefix=None;timestamp=''
 for row in rows:
  check(row['generation']>=last and row['utc']>timestamp,'time')
  timestamp=row['utc'];last=row['generation']
  for path,info in row['files'].items():
   relative=info['relative']
   check(relative in reference and path.lower().endswith('/'+relative.lower()),'archive mapping')
   parent=path[:-len(relative)]
   if prefix is None:prefix=parent
   check(parent==prefix and '/.Engacer/Temp/' in prefix,'temporary tree')
   if info['size']==reference[relative]['size'] and info['sha256']==reference[relative]['sha256']:
    matched.add(relative)
 check(matched==reference.keys(),'missing or mismatched content')
 return len(matched)
print('Distinct archive entries seen with exact length and SHA-256:',verify(rows,ref))
import copy
for mode in ('path','size','hash','drop','time'):
 bad=copy.deepcopy(rows)
 selected=next(iter(ref))
 for row in bad:
  for path,v in list(row['files'].items()):
   if v['relative']!=selected:continue
   if mode=='path':v['relative']='unrelated'
   if mode=='size':v['size']+=1
   if mode=='hash':v['sha256']='0'*64
   if mode=='drop':del row['files'][path]
 if mode=='time':bad.reverse()
 try:verify(bad,ref)
 except ValueError:continue
 raise ValueError('accepted invalid evidence '+mode)
print('Five controls rejected. Samples across catalog generations, not an installed app.')
