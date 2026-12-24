"""Independent X12 A/B evidence consistency check. This does not start QEMU."""
import re, json, hashlib, sys, struct
from pathlib import Path
from copy import deepcopy

def require(test,reason):
    if not test:raise ValueError(reason)
def fnv(blob):
    h=2166136261
    for b in blob:h=((h^b)*16777619)&0xffffffff
    return h
def sha(data):return hashlib.sha256(data).hexdigest()
def load(path):return json.loads(path.read_bytes())
def inspect(path):
    tests=['normal','independent','dependency','reboot','negative']
    data=load(path/'inputs/fixtures.json')
    observed={(phase,app):(path/f'{phase}-{app}.txt').read_text(encoding='utf8') for phase in ['independent','selected','reboot','negative'] for app in ('alpha','beta')}
    states={k:load(path/f'{k}-files.json') for k in ('pair','independent','selected','reboot','modified','rejected')}
    logs={name:(path/f'{name}.log').read_text(encoding='utf8',errors='replace') for name in tests}
    source=load(path/'source.json')
    pin=source['pin']
    require(source['proof']['source_sha256']==source['proof']['clone_sha256'],'initial clone')
    for stage in ['A','B','negative']:require(load(path/f'{stage}.json')['pin']==pin,stage)
    proof=load(path/'negative-clone.json')
    require(proof['source_sha256']==proof['clone_sha256']==load(path/'B.json')['disk'],'mutation clone')
    require(load(path/'negative.json')['disk']!=proof['clone_sha256'],'mutation digest')
    roots={k:'/Applications/Windows/'+data[k]['guid'] for k in ('alpha','beta','gamma')}
    dep=roots['alpha']+'/Dependencies/'+data['gamma']['guid']
    require(load(path/'B.json')['component']==load(path/'negative.json')['component']==dep,'dependency target')
    values=data['values']
    require(len(set(values.values()))==4,'distinct exports')
    paths={'alpha':{'probe.exe':'exe/generation-probe.exe','token.dll':'at.dll'},
           'beta':{'probe.exe':'exe/generation-probe.exe','token.dll':'bt.dll','choice.dll':'bc.dll'},
           'gamma':{'choice.dll':'gc.dll'}}
    identity={}
    for app,items in paths.items():
        require(sha((path/'inputs'/(app+'.msi')).read_bytes())==data[app]['msi'],app+' input')
        for leaf,local in items.items():
            raw=(path/'inputs'/local).read_bytes()
            require(raw[:2]==b'MZ' and raw[struct.unpack_from('<I',raw,60)[0]:][:6]==b'PE\0\0\x64\x86',local+' x64')
            require(sha(raw)==data[app]['files'][leaf],app+' source '+leaf)
            require(states['pair'][roots[app]+'/'+leaf]==sha(raw),app+' installed '+leaf)
            identity[local]=fnv(raw)
    def validate(obs,disk,serial):
        for stage,log in serial.items():
            require('M7_DESKTOP_READY build='+pin['build'] in log,stage+' build')
            require(not re.search(r'QUARANTIN|(?:code|error|status|errno)\W*(?:0x0*45d|1117)\b|ERROR_IO_DEVICE',log,re.I),stage+' storage alarm')
            jobs={'normal':6,'independent':2,'dependency':4,'reboot':2,'negative':2}[stage]
            require(log.count('M8_JOB_DONE')==jobs and 'M8_JOB_FAILED' not in log,stage+' jobs')
        for phase in disk:
            records={k.removesuffix('/product.bin') for k in disk[phase] if k.endswith('/product.bin')}
            require(records==set(roots.values())|({dep} if phase not in ('pair','independent') else set()),phase+' registered products')
        require(disk['pair']==disk['independent'],'standalone changed')
        original=disk['pair']
        selected=disk['selected']
        require({k:v for k,v in selected.items() if not k.startswith(dep+'/')}==original,'changed owner or peer')
        require(selected[dep+'/choice.dll']==data['gamma']['files']['choice.dll'],'component hash')
        require(selected==disk['reboot'],'reboot changes')
        require(disk['modified']==disk['rejected']=={**selected,dep+'/choice.dll':data['beta']['files']['choice.dll']},'unexpected mutation or side effects')
        for (stage,app),output in obs.items():
            extra=stage in ('selected','reboot')
            root=roots[app]
            expected=[(root+'/probe.exe','exe/generation-probe.exe'),(root+'/token.dll',app[0]+'t.dll')]
            result=[('T','V',values[app[0]+'t'])]
            if app=='beta' or extra:
                key='bc' if app=='beta' else 'gc'
                result.append(('C','V',values[key]))
                expected.append(((root if app=='beta' else dep)+'/choice.dll',key+'.dll'))
            else:result.append(('C','E',126))
            actual=[(k,mode,int(v,16)) for k,mode,v in re.findall(r'^READ ([TC]) ([EV]) ([a-f0-9]{8})$',output,re.M)]
            require(actual==result,stage+' '+app+' values')
            mapped=re.findall(r'^Mapped PE image: (\S+) bytes=\d+ source-fnv32=(\d+)\nPE source path: (.*)$',output,re.M)
            require(mapped==[(k.split('/')[-1],str(identity[local]),k) for k,local in expected],stage+' '+app+' PE paths/fingerprints')
    validate(observed,states,logs)
    controls=[]
    for label in ('wrong-export','peer-path','changed-peer','storage-error','removed-negative'):
        o,d,l=deepcopy((observed,states,logs))
        k=('reboot','alpha')
        if label=='wrong-export':o[k]=o[k].replace('READ C V','READ C E')
        if label=='peer-path':o[k]=o[k].replace(dep,roots['beta'])
        if label=='changed-peer':d['selected'][roots['beta']+'/product.bin']='0'*64
        if label=='storage-error':l['dependency']+='\nM8_JOB_FAILED code=0x000000000000045d\n'
        if label=='removed-negative':o['negative','alpha']=o[k]
        try:validate(o,d,l)
        except ValueError as ex:controls.append(dict(mutation=label,rejected=str(ex)))
        else:raise ValueError('mutation went undetected '+label)
    return dict(pin=pin,records=len(observed),controls=controls)
if __name__=='__main__':print(json.dumps(inspect(Path(sys.argv[1])),indent=2))
