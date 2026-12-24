import subprocess
baseline='--baseline' in sys.argv
def snapshot(label):
    with clone.open('rb') as f:
        tree=catalog(f)[1]
        rows={k:sha(read(f,v)) if v[3]==1 else 'directory' for k,v in tree.items() if k.startswith((apps,'/Data/Windows/',down+'/'))}
        for root,key in ((A,'alpha'),(B,'beta')):
            assert rows[root+'/product.bin']
            for name,h in data[key]['files'].items():assert rows[root+'/'+name]==h
        for key in ('alpha','beta','gamma'):assert rows[down+'/'+key+'.msi']==data[key]['msi']
        save(out/(label+'-files.json'),rows)
        return rows
def pe_check(path,label):
    report=subprocess.check_output(['llvm-readobj','--coff-imports','--coff-exports',path],text=True)
    (out/(label+'-pe.txt')).write_text(report.replace(str(out),'OUTPUT'))
    return report
peer=pe_check(out/'inputs'/'peer'/leaf,'peer')
assert 'Name: BundleIdentity' in peer and 'NoSuchExport' not in peer
for sym in ('BundleIdentity','NoSuchExport'):
    report=pe_check(out/'inputs'/(sym+'.exe'),sym)
    assert leaf in report and ('Symbol: '+sym) in report
def focus(root,label,want):
    choose_product(g,p,root,[A,B])
    controls=[row[5] for row in files.controls(g)]
    save(out/(label+'-controls.json'),controls)
    print(label,'assist',12308 in controls,flush=True)
    shot(g,out,label)
    assert 12301 in controls and (12308 in controls)==want
    assert (12309 in controls)==want and (12304 in controls)!=want
    assert (root+R in files.entries(g))==want
def ticket(label,owner):
    start,size=ui.symbol('apps',installed=True)
    assert size==8*10208
    slot=desktop.f.model(g)[0]
    raw=ui.memory(g,start+slot*10208+9456,752)
    generation,present,command=struct.unpack_from('<QII',raw,512)
    root=raw[:256].split(b'\0')[0].decode()
    save(out/(label+'-target.json'),dict(slot=slot,root=root,generation=generation,present=present,command=command,cleared=not any(raw),sha256=sha(raw)))
    if label.endswith('selected'):
        assert root==owner and generation>0 and present and command==2
    return not any(raw)
def start(root,exe,label,expect=None):
    choose_product(g,p,root,[A,B])
    p.desktop(12301,True)
    choose_file(g,p,root+'/'+exe)
    at=len(g.log())
    if expect:
        console=task(g,p,54011)
        assert expect in console and 'ENTERED AND COMPLETED' in console
    else:
        p.desktop(54011,True,settle=False)
        g.wait('M8_CPL3_CREATED',at,60)
        g.wait('M8_JOB_FAILED',at,90)
        p.drain()
        raw=ui.memory(g,ui.symbol('info8',installed=True)[0],496+16384)
        state,_,code=struct.unpack_from('<III',raw)
        assert state==3 and code and code!=1117
        console=raw[496:].split(b'\0')[0].decode(errors='replace')
        save(out/(label+'-failed.json'),dict(code=code,state=state))
        assert not any(k in console for k in ('READ ','ENTERED AND COMPLETED'))
    (out/(label+'.txt')).write_text(console,encoding='utf8')
    print(label,console[-290:],flush=True)
    shot(g,out,label)
    return console
initial=snapshot('installed')
assert A+R not in initial and B+R not in initial
with boot(work,clone,out,'classification') as (g,p):
    start(B,'required.exe','control','READ S %08x'%vals['peer'])
    failure=start(B,'bad.exe','missing-export')
    assert 'PE source path: '+B+'/'+leaf in failure and 'Unsupported import: '+leaf+'!NoSuchExport' in failure
    assert 'App dependency request:' not in failure
    focus(B,'peer-app',False)
    failure=start(A,'required.exe','absent-module')
    assert 'Unsupported import: '+leaf+'!BundleIdentity' in failure
    assert ('App dependency request: '+A in failure)==(not baseline)
    if not baseline:
        assert 'image=required.exe component='+leaf+' architecture=x64 required PE import, version unspecified error=126' in failure
    focus(A,'absent-app',not baseline)
before=snapshot('before')
assert B+R not in before and (A+R in before)==(not baseline)
def cancel(owner,action,prefix):
    focus(owner,prefix+'before-cancel',action==12308)
    at=len(g.log())
    p.desktop(action,True)
    assert desktop.c.flag(g,'picker12')==9 and desktop.c.flag(g,'file_dialog_state11')==10
    p.desktop(54019,True)
    desktop.c.key(g,'ctrl','a')
    desktop.c.type_text(g,down)
    desktop.c.key(g,'ret')
    p.drain()
    choose_file(g,p,down+'/gamma.msi')
    chosen=struct.unpack('<I',ui.memory(g,ui.symbol('picker12',installed=True)[0]+12,4))[0]
    assert chosen==files.entries(g)[down+'/gamma.msi']['index']
    ticket(prefix+'selected',owner)
    shot(g,out,prefix+'selected')
    p.desktop(54010,True)
    g.wait('M128_PICKER_CANCELLED',at,30)
    p.drain()
    assert desktop.c.flag(g,'file_dialog_state11')==0
    controls=[row[5] for row in files.controls(g)]
    save(out/(prefix+'after-cancel-controls.json'),controls)
    assert 54010 not in controls and 54011 not in controls
    cleared=ticket(prefix+'cancelled',owner)
    if not baseline:
        assert cleared and 12301 in controls and action in controls
    else:
        print('X12 generic picker cancellation target cleared:',cleared)
    assert 'M8_CPL3_CREATED' not in g.log()[at:]
    shot(g,out,prefix+'cancelled')
with boot(work,clone,out,'cancellation') as (g,p):
    cancel(A,12304 if baseline else 12308,'')
    if not baseline:
        cancel(B,12304,'generic-')
after=snapshot('after')
assert before==after, sorted(k for k in (before.keys()|after.keys()) if before.get(k)!=after.get(k))
with boot(work,clone,out,'restart') as (g,p):
    focus(A,'restart-missing',not baseline)
    focus(B,'restart-peer',False)
    assert 'Unsupported import: '+leaf+'!BundleIdentity' in start(A,'required.exe','still-missing')
    start(B,'required.exe','still-present','READ S %08x'%vals['peer'])
alarms={f.name:check_storage(f.read_text(encoding='utf8',errors='replace'))
        for f in out.iterdir() if f.suffix in ('.log','.txt')}
save(out/'storage-monitor.json',alarms)
assert not any(alarms.values()),alarms
print('Completed',PIN,flush=True)
