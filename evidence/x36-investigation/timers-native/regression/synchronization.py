from pathlib import Path
import tempfile,hashlib,copy
def sha(f): return hashlib.sha256(f.read_bytes()).hexdigest()
def need(x,msg):
    if not x: raise ValueError(msg)
def check(folder,stage,data,pixels):
    folder=Path(folder)
    seq=data['frames']
    def prove(history):
        k=0
        prev=-1
        closes=[]
        for i,h in enumerate(history):
            need({a:h[a] for a in ('paints','revision','synced','windows')}==h['after'],'unstable table')
            need(h['paints']>=prev and len(h['windows'])<=1,'paint regression')
            prev=h['paints']
            p=folder/f'{stage}-sample-{i:03}.png'
            need(p.name==h['name'] and h['sha256']==sha(p),'sample digest')
            win=next(iter(h['windows']),None)
            changed=k>0 and seq[k-1]['modal']!=win
            valid=h['revision']==h['synced'] and (not changed or prev>seq[k-1]['paints'])
            need(valid==h['eligible'],'wrong render selection')
            if not valid: continue
            if changed and win is None: closes.append(k)
            need(seq[k]==dict(name=f'{stage}-qmp-{k:03}.png',sample=i,modal=win,raw=h['raw'],sha256=h['sha256'],paints=prev),'sample provenance')
            k+=1
        need(k==len(seq) and len(closes)==3,'incomplete history')
        return closes
    closes=prove(data['history'])
    bad=copy.deepcopy(data['history'])
    bad[0]['after']['paints']+=1
    try: prove(bad)
    except ValueError as e: need(str(e)=='unstable table','wrong mutation rejection')
    else: raise ValueError('accepted unstable table')
    for j in closes:
        with tempfile.TemporaryDirectory() as td:
            dest=Path(td)
            clone=copy.deepcopy(seq)
            stop=next((k for k in range(j,len(seq)) if seq[k]['modal']),len(seq))
            for k,f in enumerate(clone):
                source=seq[j-1] if j<=k<stop else seq[k]
                (dest/f['name']).write_bytes((folder/source['name']).read_bytes())
                f['sha256']=source['sha256']
            try: pixels.validate(dest,stage,clone,data['actions'])
            except ValueError as e: need(str(e)=='did not close','wrong frozen image rejection')
            else: raise ValueError('persistent stale frame accepted')
    print(folder.name,stage,'paint transitions',[(seq[j-1]['paints'],seq[j]['paints']) for j in closes],'selected/total',len(seq),len(data['history']),'3 frozen frames and unstable table rejected')
