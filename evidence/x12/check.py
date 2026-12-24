"""Offline checks for saved guest observations. Run with Python 3.12. Use --iso PATH for an ISO comparison."""
from pathlib import Path
import hashlib,json,sys,re
base=Path(__file__).resolve().parent
def read(p):return json.loads(p.read_bytes())
def need(ok,why):
    if not ok: raise ValueError(why)
def digest(p):
    with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
def roots(d):
    return ['/Applications/Windows/'+d[k]['guid'] for k in ('alpha','beta','gamma')]
def subset(d,root):
    return {k:v for k,v in d.items() if k.startswith(root+'/')}
def check():
    pin=read(base/'pin.json')
    need(read(base/'base/base.json')['iso']==pin['iso'],'base media')
    if len(sys.argv)>1:
        need(sys.argv[1]=='--iso' and digest(Path(sys.argv[2]))==pin['iso'],'ISO')
    ab=base/'ab'
    for k in ['A','B','negative']:
        q=read(ab/(k+'.json'))['pin']
        need(all(q[i]==pin[i] for i in ('iso','build')),k+' media')
    d=read(ab/'fixtures.json')
    a,b,g=roots(d)
    private=a+'/Dependencies/'+d['gamma']['guid']
    v=d['values']
    need(len(set(v.values()))==4 and d['alpha']['files']['probe.exe']==d['beta']['files']['probe.exe'],'distinct DLLs and identical runner')
    states={k:read(ab/(k+'-files.json')) for k in ('pair','independent','selected','reboot','modified','rejected')}
    first=states['pair']
    need(first==states['independent'] and not any('/Dependencies/' in k for k in first),'independent')
    for root,label in zip((a,b,g),('alpha','beta','gamma')):
        need(root+'/product.bin' in first,label+' receipt')
        for leaf,h in d[label]['files'].items():need(first[root+'/'+leaf]==h,label+' '+leaf)
    installed=states['selected']
    need(installed==states['reboot'] and subset(first,b)==subset(installed,b) and subset(first,g)==subset(installed,g),'reboot or peer')
    dll=private+'/choice.dll'
    need(installed[dll]==first[g+'/choice.dll'] and private+'/product.bin' in installed,'private copy')
    need(states['modified']==states['rejected']=={**installed,dll:first[b+'/choice.dll']} and states['modified']!=installed,'negative control')
    for phase in ('independent','selected','reboot','negative'):
        for app in ('alpha','beta'):
            want=[('T','V','%08x'%v[app[0]+'t'])]
            if app=='beta':want.append(('C','V','%08x'%v['bc']))
            elif phase in ('selected','reboot'):want.append(('C','V','%08x'%v['gc']))
            else:want.append(('C','E','0000007e'))
            observed=re.findall(r'READ ([TC]) ([EV]) ([0-9a-f]{8})',(ab/(phase+'-'+app+'.txt')).read_text(encoding='utf8'))
            need(want==observed,phase+' '+app)
    c=base/'c'
    for path in [ab/'source.json',c/'first.json']:
        proof=read(path)['proof']
        need(proof['source_sha256']==proof['clone_sha256']==read(base/'base/base.json')['disk'],'clone provenance')
    result=read(c/'result.json')
    need(result['pin']==pin,'generation media')
    d=read(c/'fixtures.json')
    a,b,g=roots(d)
    private=a+'/Dependencies/'+d['gamma']['guid']
    old=read(c/'old.json')
    new=read(c/'renewed.json')
    for label in ('old','still-selected','renewed'):
        raw=(c/(label+'.bin')).read_bytes()
        info=read(c/(label+'.json'))
        need(len(raw)==752 and hashlib.sha256(raw).hexdigest()==info['sha256'] and
             int.from_bytes(raw[512:520],'little')==info['generation'] and raw.split(b'\0')[0].decode()==a,'ticket '+label)
    missing=re.findall(r'READ ([TC]) ([EV]) ([0-9a-f]{8})',(c/'missing.txt').read_text())
    need(missing==[('T','V','%08x'%d['values']['at']),('C','E','0000007e')],'missing dependency after removal')
    need(old==read(c/'still-selected.json') and old['root']==new['root']==a and old['generation']==result['old']<result['new']==new['generation'],'stale selection')
    denial=read(c/'refusal.json')
    need(denial['ticket_cleared'] and not denial['ready'] and not denial['waiting'] and 'installation changed' in denial['notice'] and 'M8_JOB_DONE' not in denial['log'],'denial')
    before,refused,accepted,last=[read(c/(k+'.json')) for k in ('before','after-refusal','after-renewal','validated')]
    need(subset(before,b) and all(subset(x,b)==subset(before,b) and not subset(x,g) for x in (refused,accepted,last)),'peer changed')
    need(not subset(refused,private) and all(x[private+'/choice.dll']==d['gamma']['files']['choice.dll'] for x in (accepted,last)),'new installation')
    for app,t,k in [('alpha','at','gc'),('beta','bt','bc')]:
        rows=re.findall(r'READ ([TC]) V ([0-9a-f]{8})',(c/(app+'.txt')).read_text())
        need(rows==[('T','%08x'%d['values'][t]),('C','%08x'%d['values'][k])],'C '+app)
    logs=list(base.rglob('*.log'))
    for p in logs:
        text=p.read_text(errors='replace')
        need(pin['build'] in text and not re.search(r'QUARANTIN|(?:code|error|status|errno)\W*(?:0x0*45d|1117)\b|ERROR_IO_DEVICE',text,re.I),p.name)
    need(len(logs)>=9,'missing serial logs')
    print('Checked A, B and C observations and',len(logs),'logs')
if __name__=='__main__':check()

