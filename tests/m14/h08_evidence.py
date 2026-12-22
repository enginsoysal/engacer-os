"""Corroborate the H08 comparison and record registration facts, without changing H05."""
from datetime import datetime
import json
from pathlib import Path
import struct
import sys
from h08_trial import save, terminal, require, sha, catalog, read


def load(p):
    return json.loads(p.read_bytes())


def check_history(logs):
    results=[]
    for p in logs:
        text=p.read_text(errors='replace')
        at=text.index('M8_CPL3_CREATED command=0x0000000000000002')
        result=terminal(text[at:])
        require(terminal(text[:at]) is None,'counted review as installation')
        require(terminal(text[at:].replace('M142_ROOT_EXIT','omitted')) is None,'missing PID accepted')
        require(terminal(text[at:]+'\nM8_JOB_DONE code=0x0000000000000000\n') is None,
                'conflicting result accepted')
        results.append(dict(log=p.name,sha256=sha(p.read_bytes()),result=result,
            quarantine=[s for s in text.splitlines() if s.startswith('M45_AHCI_CONTROLLER_QUARANTINED')],
            staging_messages=text[at:].count('Staging and checking original application files.')))
    return results


def compare(base):
    start=load(base/'base/base.json')
    runs={}
    inventories={}
    times=[]
    for name in ['solo','pair1','pair2']:
        out=base/name
        row=load(out/'result.json')
        obs=load(out/'observation.json')
        raw=(out/'serial.log').read_bytes()
        series=[json.loads(line) for line in (out/'progress.jsonl').read_text().splitlines()]
        require(row['inputs']==start and start['disk']==row['clone']['source_sha256']
                ==row['clone']['clone_sha256'],name+' disk')
        require('observer_error' not in row and obs['build_seen'] and obs['msi_unchanged'],name+' observer')
        require(sha(raw)==obs['log_sha256'] and row['result'] and
                terminal(raw[row['install_offset']:].decode(errors='replace'))==row['result']
                ==obs['serial_terminal']==series[-1]['terminal'],name+' terminal')
        times.append(tuple(datetime.fromisoformat(row[k]) for k in ('start','finish')))
        plateau=[s for s in series if s['percent']==65]
        block={}
        if plateau:
            a=plateau[0]
            b=next((s for s in series if s['elapsed']>a['elapsed'] and s['percent']!=65),plateau[-1])
            block=dict(seconds=round(b['elapsed']-a['elapsed'],2),writes=b['host_io'][1]-a['host_io'][1])
        inventories[name]=load(out/'files.json')
        dirs=[]
        if obs['controls']['product.bin']:
            with Path((out/'disk').read_text()).open('rb') as f:
                _,entries=catalog(f)
                key,=[k for k in entries if k.endswith('/product.bin')]
                journal=read(f,entries[key])
                require(sha(journal)==inventories[name]['product.bin']['sha256'],'registration changed')
                pos=1024
                while pos<len(journal):
                    kind,n=struct.unpack_from('<II',journal,pos)
                    require(n>=8 and pos+n<=len(journal),'record boundary')
                    if kind==1:
                        rel,_,size,flag,_=struct.unpack_from('<256s32sQII',journal,pos+8)
                        if flag==8:
                            path=rel.split(b'\0')[0].decode()
                            dirs.append(dict(relative=path,size=size,flag=flag,offset=pos,
                                disk_kind=entries[key[:-11]+path][3]))
                    pos+=n
        runs[name]=dict(seconds=row['elapsed'],code=row['result']['code'],quarantine=obs['quarantine'],
                        plateau65=block,matched=obs['matched_at_target'],staged=obs['staged'],
                        registration_observation=dirs,verification_error=obs.get('verification_error'))
    require(times[0][1]<min(a for a,b in times[1:]),'solo overlap')
    overlap=(min(b for a,b in times[1:])-max(a for a,b in times[1:])).total_seconds()
    require(overlap>0,'parallel runs did not overlap')
    solo=inventories['solo']
    for name in ['pair1','pair2']:
        inv=inventories[name]
        runs[name]['differences']=sorted(k for k in solo.keys()|inv.keys() if solo.get(k)!=inv.get(k))
    return dict(overlap_seconds=overlap,runs=runs)


if __name__=='__main__':
    base=Path(sys.argv[1])
    summary=compare(base)
    summary['historical']=check_history([Path(p) for p in sys.argv[2:]])
    save(base/'comparison.json',summary)
