from pathlib import Path
import subprocess,sys,json,hashlib,tempfile
p=Path(sys.argv[1])
if hashlib.sha256(p.read_bytes()).hexdigest()!='a33f62ee551ff8308edee0eb4078a14e3190d6da230c735317b1f390662c1816':raise ValueError('wrong source EXE')
with tempfile.TemporaryDirectory(dir=Path(__file__).parent) as tmp:
    subprocess.run([sys.argv[2],'x','-y','-o'+tmp,str(p.resolve())],stdout=subprocess.DEVNULL,check=True)
    records={}
    for f in sorted(Path(tmp).rglob('*')):
        if f.is_file():
            with f.open('rb') as fp:
                records[f.relative_to(tmp).as_posix()]=dict(size=f.stat().st_size,sha256=hashlib.file_digest(fp,'sha256').hexdigest())
    if len(records)!=76 or sum(item['size'] for item in records.values())!=379110558:raise ValueError('inventory')
    (Path(__file__).parent/'expected.json').write_text(json.dumps(records,indent=2))
    print(len(records),records['setup.exe'])
