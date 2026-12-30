from pathlib import Path
import re,hashlib,json,sys
w=Path(__file__).parent
for arch in ('dupfirefox','dupthunderbird'):
    q=Path(sys.argv[1])/arch/'result'
    f=q/'cpu-local-only.log'
    rows=[]
    digest=hashlib.sha256()
    cpl=ip=cs=None
    with f.open('rb') as stream:
        for line in stream:
            digest.update(line)
            if line.startswith((b'EAX=',b'RAX=')):ip=cpl=cs=None
            if line.startswith((b'EIP=',b'RIP=')):
                cpl=int(re.search(rb'CPL=(\d+)',line)[1])
                ip=int(line.split()[0].split(b'=')[1],16)
            if line.startswith(b'CS '):cs=line.decode('ascii').strip()
            if line.startswith(b'CR0=') and cpl==3:
                root=int(re.search(rb'CR3=([0-9a-f]+)',line,re.I)[1],16)
                if not ip or not cs:raise ValueError('incomplete sample')
                rows.append(dict(ip=hex(ip),cs=cs,cpl=cpl,space=hex(root)))
    result={'input_sha256':digest.hexdigest(),'bytes':f.stat().st_size,'records':rows}
    print(arch,len(rows),'CPL3 samples')
    if '--save' in sys.argv:(q/'cpu.json').write_text(json.dumps(result,indent=2)+'\\n'.replace('\\n','\n'))
    else:
        import gzip
        assert result==json.loads(gzip.decompress((w/arch/'cpu.json.gz').read_bytes()))
