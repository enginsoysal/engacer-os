"""Reproduce the X10 failure on new media, recover through Windows Apps and retry."""
import hashlib
import json
from pathlib import Path
import re
import sys
import h08_base
import h08_read
from h08_trial import run,save,read,catalog,require,sha,MSI,CMAKE_SHA,copy_sparse
from h09a_recover import recover
from fixture1 import library,StoppedDisk
from x10_msi_reference import reference


def load(path):
    return json.loads(path.read_bytes())


def disk(folder):
    return Path((folder/'disk').read_text())


def digest(path):
    with path.open('rb') as f:
        return hashlib.file_digest(f,'sha256').hexdigest()


class Delay:
    def __init__(self,sector):
        self.options=dict(fault=dict(event='write_aio',iotype='write',errno=0,
                                     sector=sector,once=True,**{'delay-ns':3000000000}))

    def capture(self,g,out,label):
        save(out/(label+'.json'),g.qmp('query-blockstats'))


def snapshot(folder,root):
    code=root.split('/')[-1]
    with disk(folder).open('rb') as f:
        gen,items=catalog(f)
        require(sha(read(f,items[MSI]))==CMAKE_SHA,'original download')
        count=int.from_bytes(read(f,items['/Data/Windows/InstallGenerations/'+code]),'little')
        def files(prefix):
            return {k[len(prefix):]:sha(read(f,v)) if v[3]==1 else None
                    for k,v in items.items() if k==prefix or k.startswith(prefix+'/')}
        return dict(generation=count,live=files(root),
                    saved=files('/Users/Owner/Documents/Recovered applications/'+code+'-0000000000000001'),
                    catalog=gen)


def legacy(base,old,out,root,mutation):
    """Import only real interrupted MSI state and generation into an owned new OS clone."""
    expected='c139bb48be0c345b3d0832b08e79e3bc53d868c928d5e4cea033041ba7934948'
    require(digest(disk(old))==expected,'unexpected H09 input')
    out.mkdir()
    _,target,proof=copy_sparse(disk(base),'h09b-legacy')
    require(proof['clone_sha256']==load(base/'base.json')['disk'],'base clone')
    (out/'disk').write_text(str(target))
    counter='/Data/Windows/InstallGenerations/'+root.split('/')[-1]
    v=StoppedDisk(target,library())
    try:
        with disk(old).open('rb') as f:
            _,items=catalog(f)
            # Match the completed H09 first boot so a negative test can compare
            # the entire image without the shell creating its welcome preference.
            welcome='/System/Settings/firstboot11-Owner.bin'
            v.put(welcome,read(f,items[welcome]))
            for k in ('/Data/Windows','/Data/Windows/InstallGenerations','/Applications/Windows'):
                v.mkdir(k)
            v.put(counter,read(f,items[counter]))
            for k in sorted(items):
                if k==root or k.startswith(root+'/'):
                    if items[k][3]==2:
                        v.mkdir(k)
                    else:
                        data=read(f,items[k])
                        if mutation=='changed':
                            data=data[:-1]+bytes([data[-1]^1])
                        v.put(k,data)
            if mutation=='extra':
                v.put(root+'/unknown.txt',b'Keep this file')
    finally:
        v.close()
    curr=snapshot(out,root)
    require((curr['live']==snapshot(old,root)['live'])==(mutation=='legacy'),'legacy copy')
    save(out/'origin.json',dict(original=expected,clone=proof,mutation=mutation,actual=curr))


def main(out,package,op,args):
    pin=load(out/'pin.json')
    build=pin['build']
    require(load(Path('dist/m14local-build-manifest.json'))['build_id']==build and
            digest(Path('dist/EngacerOS-M14LOCAL.iso'))==pin['iso'],'media changed')
    if op=='base':
        h08_base.main(out/'base',package,build,pin['iso'])
        return
    ref=reference(package,CMAKE_SHA)
    root=ref['root']
    name=args[0]
    target=out/name
    if op=='interrupt':
        run(out/'base',target,[],Delay(int(args[1])),build)
        h08_read.inspect(target,ref,build)
        obs=load(target/'observation.json')
        require(obs['serial_terminal']['code']==1117 and obs['quarantine']==[4] and
                obs['staging_messages'] and not obs['controls']['product.bin'],'not a staging timeout')
        s=snapshot(target,root)
        save(target/'interrupted.json',s)
        require(s['generation']==1 and '/.EngacerMSI/staging.bin' in s['live'] and
                s['live']['/.EngacerMSI/source.msi']==CMAKE_SHA,'intent/cache')
    elif op=='legacy':
        legacy(out/'base',Path(args[1]),target,root,name)
    elif op=='stale':
        source=out/args[1]
        target.mkdir()
        _,clone,proof=copy_sparse(disk(source),'h09b-stale')
        require(proof['clone_sha256']==load(source/'observation.json')['disk_sha256'],'source')
        (target/'disk').write_text(str(clone))
        path=root+'/.EngacerMSI/staging.bin'
        with clone.open('rb') as f:
            _,items=catalog(f)
            data=bytearray(read(f,items[path]))
        require(len(data)==1024 and int.from_bytes(data[920:928],'little')==1,'generation')
        data[920:928]=(2).to_bytes(8,'little')
        data[72:104]=bytes(32)
        data[72:104]=hashlib.sha256(data).digest()
        vol=StoppedDisk(clone,library())
        try:
            vol.put(path,bytes(data))
        finally:
            vol.close()
        require(snapshot(target,root)['live']['/.EngacerMSI/staging.bin']==sha(data),'mutation')
        save(target/'origin.json',dict(clone=proof,mutated=sha(data),generation=2))
    elif op=='recover':
        source=out/args[1]
        before=snapshot(source,root)
        require(before['generation']==1 and not before['saved'],'wrong initial state')
        original=digest(disk(source))
        recover(source,target,build=build,expected_disk=original)
        post=snapshot(target,root)
        save(target/'comparison.json',dict(before=before,after=post))
        job=load(target/'actions.json')['job']
        match=re.search(r'M8_CPL3_CREATED command=0x0*4 pid=(0x[0-9a-f]+)',job)
        require(match and digest(disk(source))==original,'job or source')
        if args[1] in ('changed','extra','badintent','denycache'):
            require('M8_JOB_FAILED' in job and 'M8_JOB_DONE' not in job and post==before and
                    digest(disk(target))==original,'unexpected modification or success')
            expected=23 if args[1] in ('changed','denycache') else 13
            require(f'M8_JOB_FAILED code=0x{expected:016x}' in job,'unexpected error')
            return
        require('M142_ROOT_EXIT pid='+match[1]+' code=0x0000000000000000' in job and
                'M8_JOB_DONE code=0x0000000000000000' in job and
                not post['live'] and post['saved']==before['live'] and post['generation']==1,'recovery')
        info=load(out/'base/base.json')
        info.update(disk=digest(disk(target)),before=post['catalog'])
        save(target/'base.json',info)
    elif op=='install':
        source=out/args[1]
        run(source,target,[],build=build)
        h08_read.inspect(target,ref,build)
        obs=load(target/'observation.json')
        post=snapshot(target,root)
        save(target/'final.json',post)
        require(obs['serial_terminal']['code']==0 and not obs['quarantine'] and
                obs['verification']['matched']==9115 and
                obs['verification']['product']['install_generation']==post['generation']==2 and
                '/.EngacerMSI/staging.bin' not in post['live'] and
                post['saved']==load(source/'comparison.json')['before']['live'],'reinstallation')
    else:
        raise ValueError(op)


if __name__=='__main__':
    require(__debug__,'enable assertions')
    main(Path(sys.argv[1]).resolve(),Path(sys.argv[2]),sys.argv[3],sys.argv[4:])
