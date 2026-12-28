from pathlib import Path
import json,re,hashlib,sys
# Keep only the CPU instruction address, code segment, privilege and zero/nonzero
# test of API return values. Full register dumps stay in the local trial directory.
w=Path(__file__).parent
for short in ['firefox','thunderbird']:
    path=Path(sys.argv[1])/(('ag2' if short=='thunderbird' else 'arg')+short)
    f=path/'cpu-local-only.log'
    assert f.stat().st_size<256*1024
    capture=f.read_text(errors='replace')
    refs=json.loads((w/'reference.json').read_bytes())['seal'+short]
    entry=refs['base']+refs['entry']
    rows=[]
    for group in re.split(r'(?m)(?=^(?:RAX|EAX)=)',capture):
        ip=re.search(r'\b[ER]IP=([0-9a-f]+)',group,re.I)
        cs=re.search(r'\bCS\s*=\s*([0-9a-f]+).*',group,re.I)
        cpl=re.search(r'CPL=(\d+)',group,re.I)
        if not ip or not cs or not cpl:continue
        va=int(ip[1],16)
        if int(cs[1],16)!=0x3b or int(cpl[1])!=3:continue
        row=dict(ip=hex(va),cs=cs[0].strip(),cpl=int(cpl[1]))
        if va in (0x400002f7,0x40000207):
            row['nonzero_eax']=bool(int(re.search(r'\b[ER]AX=([0-9a-f]+)',group,re.I)[1],16)&0xffffffff)
        rows.append(row)
    result={'input_sha256':hashlib.sha256(f.read_bytes()).hexdigest(),'bytes':f.stat().st_size,'records':rows}
    print(short,result)
    if '--save' in sys.argv:(path/'cpu.json').write_text(json.dumps(result,indent=2)+'\n')
    else:assert result==json.loads((w/(('ag2' if short=='thunderbird' else 'arg')+short)/'cpu.json').read_bytes())
