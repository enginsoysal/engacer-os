from pathlib import Path
import struct,json,sys,hashlib
after=Path(__file__).parent
before=Path(sys.argv[1])
def need(cond,msg):
    if not cond: raise ValueError(msg)
def info(p):return json.loads(p.read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
need(info(after/'native.json')['build']!=info(before/'native.json')['build'],'different build')
for n in ('probe.c','challenge.bin'):
    need((after/n).read_bytes()==(before/n).read_bytes(),n)
for key in ('dac32','dac64'):
    old=info(before/key/'fixtures.json')
    new=info(after/key/'fixtures.json')
    need(old==new and new['challenge']==sha((after/'challenge.bin').read_bytes()),'fixture digests')
    print(key,'identical PE',old['daclprobe']['files']['daclprobe.exe'],'identical MSI',old['daclprobe']['sha256'],'identical challenge',old['challenge'])
    for file,want in [('report.bin',[298,299,300,304,305,306]),('restart.bin',[313,315])]:
        a=struct.unpack('<320I',(before/key/file).read_bytes())
        b=struct.unpack('<320I',(after/key/file).read_bytes())
        changes=[i for i in range(len(a)) if i!=1 and a[i]!=b[i]]
        need(changes==want,'unexpected deltas '+str(changes))
        print(file,'changed indices excluding PID',changes)

