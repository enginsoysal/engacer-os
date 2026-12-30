from pathlib import Path
import json,re,sys,collections
from exports_check import checked
def timeline(folder,sample=None):
    info=json.loads((folder/'observation.json').read_text())['api_map']
    checked(info)
    points={(0x40000000+16*i if i<251 else 0x40002000+16*(i-251)):r[0] for i,r in enumerate(info['kernel_slots'])}
    points.update(dict(zip(info['exports'],info['names'])))
    def address(file):
        path=folder/file
        if not path.exists():path=folder.parent/file
        data=path.read_text()
        return sum(int(re.search(k+r': (0x[0-9A-Fa-f]+)',data)[1],16) for k in ('AddressOfEntryPoint','ImageBase'))
    parent,child=address('headers.log'),address('imports.log')
    if sample is not None:rows=sample
    elif (folder/'cpu.json').is_file():rows=json.loads((folder/'cpu.json').read_bytes())['records']
    else:
        import gzip
        rows=json.loads(gzip.decompress((folder/'cpu.json.gz').read_bytes()))['records']
    selected=[]
    for r in rows:
        if r['cpl']!=3 or 'DPL=3 CS32' not in r['cs']:raise ValueError('not user x86')
        ip=int(r['ip'],16)
        if ip in [parent,child]:
            # A repeated entry-PC sample with no intervening API and the same CR3
            # is an observation of the same stream. Preserve every raw record.
            if selected and selected[-1]==(ip,r['space'],[]):continue
            selected.append((ip,r['space'],[]))
            continue
        if ip not in points:raise ValueError('not a thunk '+hex(ip))
        for p,space,hist in reversed(selected):
            if space==r['space']:
                hist.append(points[ip])
                break
        else:raise ValueError('no entry for address space '+str(r))
    if [v[0] for v in selected]!=[parent,child]:raise ValueError('missing child entry')
    if any(selected[i][1]==selected[i+1][1] for i in [0]):raise ValueError('shared address space')
    return selected
if __name__=='__main__':
    for name in ('dupfirefox','dupthunderbird'):
        q=Path(__file__).parent/name
        if (q/'result').exists():q=q/'result'
        for ip,space,hist in timeline(q):
            print(name,hex(ip),space,len(hist),'UILang',hist.count('GetUserDefaultUILanguage'),'admin',hist.count('IsUserAnAdmin'),'tail',' '.join(hist[-18:]))

