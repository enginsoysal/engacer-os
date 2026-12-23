"""Recheck recorded results offline with Python 3.12. Does not launch a VM."""
import json,sys,subprocess,re,hashlib
from pathlib import Path
assert __debug__
root=Path(__file__).resolve().parent
load=lambda p: json.loads(p.read_bytes())
record=load(root/'results.json')
for case in record['children']:
    subprocess.run([sys.executable,'-B',root/'judge.py',root/case],check=True)
    assert load(root/case/'verdict.json')==record['children'][case]
for case,expected in record['desktop'].items():
    path=root/case
    pin=load(path/'pin.json')
    assert pin['pin']==record['pin'] and pin['commit']==record['commit']
    peak=load(path/'live4.json')
    end=load(path/'after.json')
    assert len(set(expected['pids']))==5
    assert [j['pid'] for j in peak['jobs']]==expected['pids']
    assert all(j['state']==1 for j in peak['jobs'])
    assert [j['status'] for j in end['jobs']]==[1223,0,0,0,0]
    assert not (path/'o0').exists()
    assert len(end['slots'])==int(expected['peer'])
    assert all(s['service_state']==4 for s in end['slots'].values())
    bad=[]
    for i,job in enumerate(peak['jobs']):
        assert job['output'].strip().endswith('TASK-'+pin['tags'][i])
        data=(path/f'i{i}').read_bytes()
        assert len(data)==4096 and hashlib.sha256(data).hexdigest()==pin['driver'][f'/Users/Owner/Documents/{case}i{i}']
        if not i:continue
        output=(path/f'o{i}').read_bytes()
        pid=job['pid']
        assert len(output)==4104 and int.from_bytes(output[4096:4100],'little')==pid
        for offset in range(0,4096,4):
            value=int.from_bytes(data[offset:offset+4],'little')^(pid+i*65536+offset//4)
            bad.extend([i,offset+j] for j,b in enumerate(value.to_bytes(4,'little')) if b!=output[offset+j])
    assert bad==([[3,148]] if case=='013ccc7e16fd6a' else [])
    print(case,'unexpected bytes' if bad else 'matched',bad)
for f in root.rglob('*.log'):
    assert not re.search(rb'QUARANTIN|\b1117\b|\b0x0*45d\b|KERNEL_PANIC',f.read_bytes(),re.I),f
assert load(root/'vcca/result.json')['passed'] and load(root/'concca/result.json')['passed']
print('Recorded checks passed, including expected rejection of the corrupt output.')

