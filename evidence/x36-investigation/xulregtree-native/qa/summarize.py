from pathlib import Path
import re,hashlib,json,sys
w=Path(__file__).parent
for arch in ('vri64',):
    q=Path(sys.argv[1])/arch/'result'
    f=q/'cpu-local-only.log'
    assert f.stat().st_size<1024*1024
    capture=f.read_text(errors='replace')
    rows=[]
    for group in re.split(r'(?m)(?=^(?:RAX|EAX)=)',capture):
        ip=re.search(r'\b[ER]IP=([0-9a-f]+)',group,re.I)
        cs=re.search(r'\bCS\s*=\s*([0-9a-f]+).*',group,re.I)
        cpl=re.search(r'CPL=(\d+)',group,re.I)
        if not ip or not cs or not cpl or int(cpl[1])!=3:continue
        rows.append(dict(ip=hex(int(ip[1],16)),cs=cs[0].strip(),cpl=int(cpl[1])))
    result={'input_sha256':hashlib.sha256(f.read_bytes()).hexdigest(),'bytes':f.stat().st_size,'records':rows}
    print(arch,result)
    if '--save' in sys.argv:(q/'cpu.json').write_text(json.dumps(result,indent=2)+'\n')
    else:assert result==json.loads((w/arch/'cpu.json').read_bytes())

from pathlib import Path
import re,hashlib,json,sys
w=Path(__file__).parent
for arch in ('vri64',):
    q=Path(sys.argv[1])/arch/'result'
    f=q/'cpu-second.log'
    assert f.stat().st_size<1024*1024
    capture=f.read_text(errors='replace')
    rows=[]
    for group in re.split(r'(?m)(?=^(?:RAX|EAX)=)',capture):
        ip=re.search(r'\b[ER]IP=([0-9a-f]+)',group,re.I)
        cs=re.search(r'\bCS\s*=\s*([0-9a-f]+).*',group,re.I)
        cpl=re.search(r'CPL=(\d+)',group,re.I)
        if not ip or not cs or not cpl or int(cpl[1])!=3:continue
        rows.append(dict(ip=hex(int(ip[1],16)),cs=cs[0].strip(),cpl=int(cpl[1])))
    result={'input_sha256':hashlib.sha256(f.read_bytes()).hexdigest(),'bytes':f.stat().st_size,'records':rows}
    print(arch,result)
    if '--save' in sys.argv:(q/'second.json').write_text(json.dumps(result,indent=2)+'\n')
    else:assert result==json.loads((w/arch/'second.json').read_bytes())
