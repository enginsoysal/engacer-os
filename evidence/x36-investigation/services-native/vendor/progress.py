from pathlib import Path
w=Path(__file__).parent
import time,datetime,json
s=(w/'imports.py').read_text(encoding="utf-8-sig")
for i in range(13):
    exec(compile(s[:s.index('        for path,entry')]+"""        record={'utc':datetime.datetime.now(datetime.timezone.utc).isoformat(),'generation':gen,'files':{path:{'bytes':len(blob),'sha256':hashlib.sha256(blob).hexdigest()} for path,entry in tree.items() if entry[3]==1 and '/.Engacer/Temp/' in path and path.endswith('.ini') and len(blob:=h.read(f,entry))>0}}
        if h.catalog(f)[0]==gen:
            with (d/'progress.jsonl').open('a') as dst:dst.write(json.dumps(record)+'\\n')
            print(d.parent.name,gen,sum(v['bytes'] for v in record['files'].values()),flush=True)
""",'progress.py','exec'),globals())
    time.sleep(3)

