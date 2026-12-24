def snapshot(label):
    with clone.open('rb') as f:
        tree=catalog(f)[1]
        rows={k:sha(read(f,v)) for k,v in tree.items() if v[3]==1 and k.startswith((apps,'/Data/Windows/',down+'/'))}
        for path in (A+R,B+R):
            if path in rows:
                (out/(label+('-alpha' if path==A+R else '-beta')+'.bin')).write_bytes(read(f,tree[path]))
        for root,key in ((A,'alpha'),(B,'beta')):
            assert rows[root+'/product.bin']
            for name,h in data[key]['files'].items():assert rows[root+'/'+name]==h
        for key in ('alpha','beta','gamma'):assert rows[down+'/'+key+'.msi']==data[key]['msi']
        save(out/(label+'-files.json'),rows)
        return rows
def focus(root,label):
    choose_product(g,p,root,[A,B])
    addr,n=ui.symbol('apps',installed=True)
    slot=desktop.f.model(g)[0]
    assert n==8*10208 and 0<=slot<8
    header=ui.memory(g,addr+slot*10208,620)
    (out/(label+'-selection.bin')).write_bytes(header)
    assert struct.unpack_from('<III',header)==(2,1,0) and header[100:356].split(b'\0')[0].decode()==root
    controls=[row[5] for row in files.controls(g)]
    save(out/(label+'-controls.json'),controls)
    print(label,'assist',12308 in controls,flush=True)
    shot(g,out,label)
    return 12308 in controls
def run(root,exe,label,expect=None):
    choose_product(g,p,root,[A,B])
    p.desktop(12301,True)
    choose_file(g,p,root+'/'+exe)
    at=len(g.log())
    if expect:
        console=task(g,p,54011)
    else:
        p.desktop(54011,True,settle=False)
        g.wait('M8_CPL3_CREATED',at,60)
        g.wait('M8_JOB_FAILED',at,90)
        p.drain()
        raw=ui.memory(g,ui.symbol('info8',installed=True)[0],496+16384)
        state,_,code=struct.unpack_from('<III',raw)
        assert state==3 and code
        console=raw[496:].split(b'\0')[0].decode(errors='replace')
        save(out/(label+'-failed.json'),dict(code=code,state=state))
    (out/(label+'.txt')).write_text(console,encoding='utf8')
    print(label,console[-290:],flush=True)
    shot(g,out,label)
    if expect:
        assert 'READ '+expect+'\nENTERED AND COMPLETED\n' in console,console
        assert 'App dependency request:' not in console
    else:
        assert 'ENTERED AND COMPLETED' not in console and 'READ ' not in console
    return console
initial=snapshot('installed')
assert A+R not in initial and B+R not in initial
with boot(work,clone,out,'classification') as (g,p):
    run(A,'probe.exe','optional','E 0000007e')
    assert not focus(A,'optional-owner') and A+R not in files.entries(g)
    run(B,'required.exe','peer-static','S %08x'%vals['peer'])
    run(B,'bad.exe','missing-symbol')
    assert not focus(B,'symbol-owner') and B+R not in files.entries(g)
    failure=run(A,'required.exe','required')
    help_visible=focus(A,'required-owner')
    assert not focus(B,'peer-owner') and B+R not in files.entries(g)
    if '--baseline' not in sys.argv:
        assert help_visible and A+R in files.entries(g)
        assert 'App dependency request: '+A in failure and leaf in failure
classified=snapshot('classified')
if '--baseline' in sys.argv:
    assert not help_visible and classified==initial and 'App dependency request:' not in failure
    print('X12 baseline',help_visible);sys.exit()
exec((w/'resolve.py').read_text())

