"""Read the actual QMP counters, serial events, and offline observations. No guest writes."""
import json
from pathlib import Path
import re
import sys
from h08_trial import require, save, sha, terminal, BUILD, CMAKE_SHA
from h09_reboot import state


def get(path):
    return json.loads(path.read_bytes())


def device(path):
    d,=[item for item in get(path)['devices'] if item.get('device')=='target']
    return d['stats']


def summarize(a,b,key):
    name=key+'_latency_histogram'
    initial,end=a[name],b[name]
    cuts=end['boundaries']
    require(cuts==initial['boundaries']==sorted(set(cuts)) and 10**9 in cuts,'boundaries')
    bins=[y-x for x,y in zip(initial['bins'],end['bins'],strict=True)]
    count=b[key+'_operations']-a[key+'_operations']
    require(len(bins)==len(cuts)+1 and min(bins)>=0 and count==sum(bins)>0,'coverage '+key)
    total=b[key+'_total_time_ns']-a[key+'_total_time_ns']
    require(total>=sum(n*t for n,t in zip(bins,[0]+cuts)) and
            (bins[-1] or total<=sum(n*t for n,t in zip(bins,cuts))),'time '+key)
    def interval(p):
        seen=0
        for i,n in enumerate(bins):
            seen+=n
            if seen*100>=count*p:
                return [(0 if i==0 else cuts[i-1])/1e6,cuts[i]/1e6 if i<len(cuts) else None]
    return dict(count=count,mean_ms=total/count/1e6,p99_ms=interval(99),max_ms=interval(100),
                at_least_1s=sum(bins[cuts.index(10**9)+1:]),
                failures=b['failed_'+key+'_operations']-a['failed_'+key+'_operations'])


def latency(folder):
    row=get(folder/'result.json')
    obs=get(folder/'observation.json')
    require(row.get('closed') and not row.get('observer_error') and
            row['clone']['clone_sha256']==row['inputs']['disk']==
            'e3d777e1fe40457e5b14857ea4d2bff4909b9f541e6ebbb308a9d961771e3f44','origin')
    require(row['inputs']['iso']=='6cb0daf72802204b7c4645ac38a4b5ea45ab0536749f051b6011ca60fa9713ff'
            and row['inputs']['msi']==CMAKE_SHA and obs['msi_unchanged'],'source')
    require(not any('blkdebug' in a or '.iso' in a.lower() for a in get(folder/'args.json')),'media')
    raw=(folder/'serial.log').read_bytes()
    require(sha(raw)==obs['log_sha256'] and ('M7_DESKTOP_READY build='+BUILD).encode() in raw,'log')
    result=terminal(raw[row['install_offset']:].decode(errors='replace'))
    require(result and result==obs['serial_terminal']==row['result'],'terminal')
    if not result['code']:
        require(obs['verification']['matched']==obs['matched_at_target']==9115 and
                not obs['bad_crc'] and not obs['quarantine'] and not obs['staged'],'installation')
    first=device(folder/'before-stats.json')
    last=device(folder/'after-stats.json')
    frames=[json.loads(line)['stats'] for line in (folder/'stats.jsonl').read_text().splitlines()]
    require(len(frames)>=2,'samples')
    report={'result':result,'samples':len(frames),'quarantine':obs['quarantine']}
    for k in ('rd','wr','flush'):
        prev=first
        for f in frames+[last]:
            require(all(x<=y for x,y in zip(prev[k+'_latency_histogram']['bins'],
                    f[k+'_latency_histogram']['bins'],strict=True)),'counter reset')
            prev=f
        report[k]=summarize(first,last,k)
    return report


def recovery(root):
    folder=root/'recover'
    retry=root/'again'
    actions=get(folder/'actions.json')
    raw=(folder/'serial.log').read_text(errors='replace')
    require(actions['inventory']==[12004] and 12002 in actions['selected']
            and 12003 in actions['confirm'],'recovery path')
    events=re.findall(r'^M8_CPL3_CREATED command=0x0*4 pid=(0x[0-9a-f]+)$',raw,re.M)
    require(len(events)==1,'remove process')
    tail=raw[raw.rindex('M8_CPL3_CREATED'):]
    require('No valid product or recovery record was found.' in tail and
            'M142_ROOT_EXIT pid='+events[0]+' code=0x0000000000000001' in tail and
            'M8_JOB_FAILED code=0x0000000000000001' in tail and 'M8_JOB_DONE' not in tail,'failure evidence')
    pre=get(folder/'pre.json')
    require(pre['disk']=='c139bb48be0c345b3d0832b08e79e3bc53d868c928d5e4cea033041ba7934948'
            and [v for v in pre['items'].values() if v is not None]==[CMAKE_SHA],'H09 source')
    for f in (folder,retry):
        require(pre==get(f/'pre.json')==get(f/'post.json')==state(Path((f/'disk').read_text())),'disk')
        require('M7_DESKTOP_READY build='+BUILD in (f/'serial.log').read_text(errors='replace'),'boot')
    controls=get(retry/'actions.json')['selected']
    require(12002 in controls and not {12001,12003}.intersection(controls),'retry available')
    return dict(recovery='FAILED',code=1,unchanged_disk=pre['disk'],retry_controls=controls)


if __name__=='__main__':
    root=Path(sys.argv[1])
    require(len(sys.argv)>2,'specify runs')
    failed=False
    for name in sys.argv[2:]:
        data=recovery(root) if name=='recover' else latency(root/name)
        save(root/(name+'-checked.json'),data)
        print(name,data)
        failed |= data.get('recovery')=='FAILED' or bool(data.get('result',{}).get('code'))
    sys.exit(int(failed))
