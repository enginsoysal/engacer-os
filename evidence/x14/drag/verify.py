"""Check public evidence offline, including deliberately damaged evidence copies."""
import hashlib,sys,json,re,zipfile
from pathlib import Path
w=Path(__file__).resolve().parent
def sha(data):return hashlib.sha256(data).hexdigest()
def jsonfile(directory,name):return json.loads((directory/(name+'.json')).read_bytes())
def need(ok,key):
    if not ok:raise ValueError(key)
def logcheck(path,build,job):
    log=path.read_text(encoding="utf8")
    need('M7_DESKTOP_READY build='+build in log and not alarms(log),'storage or build')
    need(log.count('M8_CPL3_CREATED command=')==len(job),'unexpected extra job')
    need([int(i,16) for i in re.findall(r'M8_CPL3_CREATED command=(0x[0-9a-f]+)',log)]==job,'job mismatch')
    need('M8_JOB_FAILED' not in log and 'M142_FAULT' not in log,'job failure')
    if job==[3]:need('M142_ROOT_EXIT' not in log,'FM exited')
    else:need(log.count('M8_JOB_DONE code=0x0000000000000000')==2,'install')
def alarms(log):
    return re.search(r'QUARANTIN|(?:code|error|status|errno)\W*(?:0x0*45d|1117)\b|ERROR_IO_DEVICE',log,re.I)
A='/Applications/Windows/{23170F69-40C1-2702-2606-000001000000}'
MSI='/Users/Owner/Downloads/7z2606-x64.msi'
HASHES={MSI:'6dc822569e777d9a3ecd5ffcbc22b55600af87e6c5d9810a64e8566cf5a4af9f',
        A+'/7zFM.exe':'a12710799d5cb9b3076b86dd0f92d4a503b7062bc3efac62b7f4cb8a74e05931',
        A+'/7z.dll':'500db9eb17f3c21b729ba41dd02ecfe1823da05028c7e4ba129084cc74cc364e'}
def inspect(inst,dirs):
    pin=jsonfile(inst,'source')['pin']
    record=jsonfile(inst,'installed')
    need(record['pin']==pin and record['hashes']==HASHES,'7-Zip identity')
    logcheck(inst/'normal.log',pin['build'],[1,2])
    inputs=jsonfile(inst,'inputs')
    inner=inputs['inner']
    with zipfile.ZipFile(inst/inputs['zip']) as z:
        need(z.namelist()==[inner] and z.testzip() is None,'input ZIP')
        body=z.read(inner)
    plain=(inst/inputs['plain']).read_bytes()
    need(inputs['hashes']=={inner:sha(body),inputs['plain']:sha(plain)} and len(body)>4096 and len(plain)>4096,'inputs')
    fingerprint=jsonfile(inst,'mapped')
    tested=set()
    rejected=[]
    for d in dirs:
        info=jsonfile(d,'source')
        need(info['pin']==pin and info['proof']['source_sha256']==record['disk']==info['proof']['clone_sha256'],'clone')
        mode=info['mode'];action=info['action']
        need(mode in ('archive','plain') and action in ('cancel','drop'),'mode')
        logcheck(d/'drag.log',pin['build'],[3])
        before=jsonfile(d,'before-files');after=jsonfile(d,'after-files')
        for k,v in HASHES.items():need(before[k]==v==after[k],k)
        source=d/'source.txt'
        text=source.read_text(encoding='utf8')
        for k in ([A+'/7zFM.exe',A+'/7z.dll'] if mode=='archive' else [A+'/7zFM.exe']):
            need('PE source path: '+k+'\n' in text and 'source-fnv32='+str(fingerprint[k])+'\n' in text,'mapping')
        capture=jsonfile(d,'capture')
        moves=jsonfile(d,'motion')
        held=jsonfile(d,'held-views')
        need(any(v['visible'] and v['class_name']=='SysListView32' and v['handle']==capture['held'] for v in held),'list capture')
        for label in ('source','outside','released','navigated','final'):
            view=jsonfile(d,label+'-views')
            in_archive=(mode=='archive')!=(label in ('navigated','final'))
            suffix='\\Documents\\'+(inputs['zip']+'\\' if in_archive else '')
            need(any(v['class_name']=='7-Zip::FM' and v['visible'] and v['title'].endswith(suffix) for v in view),'source or FM crash')
        need(len(moves)==3 and moves[-1]==[1210,680] and moves[0][0]<moves[1][0]<moves[-1][0],'cursor')
        leaf=inner if mode=='archive' else inputs['plain']
        raw=body if mode=='archive' else plain
        dest='/Users/Owner/Desktop/'+leaf
        need(before['/Users/Owner/Documents/'+inputs['zip']]==sha((inst/inputs['zip']).read_bytes()) and before['/Users/Owner/Documents/'+inputs['plain']]==sha(plain),'source files')
        need(dest not in before,'existing destination')
        def check(entries,captured,bytes_out):
            need(captured['source']==captured['released']==captured['final']==0 and captured['held']==captured['outside']!=0,'capture')
            def user(tree):return {k:v for k,v in tree.items() if k.startswith('/Users/Owner/')}
            expected=user(before)
            if action=='cancel':
                need(captured['escaped']==0 and bytes_out is None,'escape')
            else:
                need(bytes_out==raw,'content')
                expected[dest]=sha(raw)
            need(user(entries)==expected,'changed user files')
        file=d/'after-desktop.bin';actual=file.read_bytes() if file.exists() else None
        check(after,capture,actual)
        tested.add((mode,action))
        def expect_failure(name,*args):
            try:check(*args)
            except ValueError as e:rejected.append([mode,action,name,str(e)])
            else:raise ValueError('mutation accepted '+name)
        expect_failure('missing source',{k:v for k,v in after.items() if k!='/Users/Owner/Documents/'+inputs['zip']},capture,actual)
        if action=='drop':
            expect_failure('target absent',before,capture,actual)
            expect_failure('corrupt contents',after,capture,bytes([actual[0]^1])+actual[1:])
        else:
            expect_failure('escape ignored',after,dict(capture,escaped=capture['held']),None)
            expect_failure('unwanted copy',dict(after,**{dest:sha(raw)}),capture,None)
    need(any({(m,'drop'),(m,'cancel')}<=tested for m in ['archive','plain']),'missing matched pair')
    for s in ('M8_JOB_FAILED code=0x000000000000045d','status=1117','ERROR_IO_DEVICE','QUARANTINED'):
        need(alarms(s),'storage checker')
    return dict(pin=pin,cases=sorted(tested),rejected=rejected)
if __name__=='__main__':
    need(jsonfile(w,'source')==jsonfile(w/'install','source'),'base reference')
    proof=inspect(w/'install',sorted(w.glob('trial-*')))
    need(json.loads(json.dumps(proof))==jsonfile(w,'results'),'summary')
    print(json.dumps(proof,indent=2))
