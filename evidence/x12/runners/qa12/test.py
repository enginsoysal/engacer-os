from driver import *
def run(src,out):
    orig=pin(src)
    out.mkdir()
    desktop.c.OUT=out
    data=fixtures.make(out/'inputs')
    assert len(set(data['values'].values()))==4
    roots=[apps+data[k]['guid'] for k in ('alpha','beta')]
    a,b=roots
    roots.append(apps+data['gamma']['guid'])
    dep=a+'/Dependencies/'+data['gamma']['guid']
    vals=data['values']
    work,clone,proof=copy_sparse(disk(src),'qa12')
    assert proof['clone_sha256']==proof['source_sha256']==orig['disk'] and disk(src).resolve()!=clone.resolve()
    save(out/'source.json',dict(pin=PIN,proof=proof))
    (out/'disk').write_text(str(clone))
    with clone.open('rb') as f:
        tree=catalog(f)[1]
        assert not any(k.startswith(apps) for k in tree)
    vol=StoppedDisk(clone,library())
    try:
        for label in ('alpha','beta','gamma'):
            path=down+'/'+label+'.msi'
            assert path not in tree
            vol.put(path,(out/'inputs'/(label+'.msi')).read_bytes())
    finally:vol.close()
    with boot(work,clone,out,'normal') as (g,p):
        for label in ('alpha','beta','gamma'):
            print('install',label,flush=True)
            result=install(g,p,label)
            (out/(label+'.txt')).write_text(result,encoding='utf8')
            assert apps+data[label]['guid']+'/product.bin' in files.entries(g)
            shot(g,out,label)
    def audit(name,extra):
        with clone.open('rb') as f:
            tree=catalog(f)[1]
            fileset={k:sha(read(f,v)) for k,v in tree.items() if k.startswith(apps) and v[3]==1}
            products={k.removesuffix('/product.bin') for k in fileset if k.endswith('/product.bin')}
            assert products==set(roots+([dep] if extra else [])),products
            for root,label in [(a,'alpha'),(b,'beta'),(roots[-1],'gamma')]+([(dep,'gamma')] if extra else []):
                for leaf,checksum in data[label]['files'].items():assert fileset[root+'/'+leaf]==checksum
            assert not any(k.startswith((a+'/Dependencies/',b+'/Dependencies/')) for k in tree if not extra or not (k==dep or k.startswith(dep+'/'))),list(fileset)
            for label in ('alpha','beta','gamma'):
                assert sha(read(f,tree[down+'/'+label+'.msi']))==data[label]['msi']
            save(out/(name+'-files.json'),fileset)
            return fileset
    before=audit('pair',False)
    def trial(g,p,phase,extra):
        for root,key,t,c in [(a,'alpha',vals['at'],vals['gc'] if extra else None),(b,'beta',vals['bt'],vals['bc'])]:
            result=observe(g,p,root,roots)
            (out/(phase+'-'+key+'.txt')).write_text(result,encoding='utf8')
            print(key,re.findall('READ . . ........',result),flush=True)
            check_output(result,t,c)
            paths=[root+'/probe.exe',root+'/token.dll']
            if c is not None:paths.append((dep if root==a else b)+'/choice.dll')
            assert re.findall('PE source path: (.*)',result)==paths,result
            try:check_output(result,t^1,c)
            except AssertionError:pass
            else:raise ValueError('wrong export accepted')
            shot(g,out,phase+'-'+key)
    with boot(work,clone,out,'independent') as (g,p):
        trial(g,p,'independent',False)
    assert before==audit('independent',False)
    save(out/'A.json',dict(disk=digest(clone),pin=PIN,controls='wrong export rejected'))
    with boot(work,clone,out,'dependency') as (g,p):
        choose_product(g,p,a,roots)
        result=review(g,p)
        (out/'review.txt').write_text(result,encoding='utf8')
        shot(g,out,'review')
        p.desktop(12001,True)
        result=task(g,p,12003,timeout=420)
        (out/'add.txt').write_text(result,encoding='utf8')
        assert dep+'/product.bin' in files.entries(g)
        trial(g,p,'selected',True)
    after=audit('selected',True)
    assert {k:v for k,v in after.items() if not k.startswith(dep+'/')}==before
    with boot(work,clone,out,'reboot') as (g,p):
        trial(g,p,'reboot',True)
    assert after==audit('reboot',True)
    assert digest(disk(src))==orig['disk']
    save(out/'B.json',dict(disk=digest(clone),pin=PIN,component=dep))
    initial=clone
    work,clone,proof=copy_sparse(initial,'qa12negative')
    assert proof['source_sha256']==proof['clone_sha256']==load(out/'B.json')['disk']
    (out/'negative-disk').write_text(str(clone))
    save(out/'negative-clone.json',proof)
    vol=StoppedDisk(clone,library())
    try:
        vol.put(dep+'/choice.dll',(out/'inputs/bc.dll').read_bytes())
    finally:vol.close()
    def swapped(phase):
        with clone.open('rb') as f:
            tree=catalog(f)[1]
            fileset={k:sha(read(f,v)) for k,v in tree.items() if k.startswith(apps) and v[3]==1}
            assert fileset=={**after,dep+'/choice.dll':data['beta']['files']['choice.dll']}
            save(out/(phase+'-files.json'),fileset)
    swapped('modified')
    with boot(work,clone,out,'negative') as (g,p):
        trial(g,p,'negative',False)
    swapped('rejected')
    assert digest(initial)==proof['source_sha256']
    save(out/'negative.json',dict(disk=digest(clone),pin=PIN,component=dep))
    print('verified',out)
if __name__=='__main__':run(Path(sys.argv[1]).resolve(),w/sys.argv[2])
