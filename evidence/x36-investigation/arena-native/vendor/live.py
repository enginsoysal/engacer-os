from base import *
import sys,json,time
if not __debug__:raise RuntimeError('No -O')
w=Path(__file__).parent
for name in ('firefox','thunderbird'):
 disk=Path((Path('../dev36')/('arq'+name)/'disk').read_text()).resolve()
 assert disk.is_relative_to((w/'scratch').resolve()) and disk.name=='owned.img'
 for i in range(5):
    with disk.open('rb') as f:
        gen,tree=h.catalog(f)
        records={}
        for path,entry in tree.items():
            if entry[3]!=1:continue
            if '/.Engacer/Temp/' not in path:continue
            blob=h.read(f,entry)
            if blob:records[path]=[len(blob),h.sha(blob)]
        end,again=h.catalog(f)
        if gen!=end or sorted(tree)!=sorted(again):continue
        if not all(h.sha(h.read(f,again[p]))==v[1] for p,v in records.items()):continue
        if h.catalog(f)[0]!=gen:continue
    print(name,gen,len(records),list(records)[-2:])
    if records:
        (w/(name+'-transient-'+str(gen)+'.json')).write_text(json.dumps(dict(generation=gen,files=records),indent=2))
    else:print([p for p in tree if 'Temp' in p][-2:])
    break

