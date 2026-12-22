"""Connect both H10 runs to source disks and reject cross-run outputs."""
from pathlib import Path
import sys
from h10_guest import (load, save, PIN, MAKE, EXE, media, disk, digest, require, fresh,
                       catalog, project_files, CMAKE_SHA, check_trace)
from h10_use import verify


def reject(func,reason):
    try:
        func()
    except ValueError as exc:
        require(str(exc)==reason,'unexpected rejection: '+str(exc))
        return str(exc)
    raise RuntimeError('accepted '+reason)


def check(folder,source,number):
    token=verify(folder)
    row=load(folder/'verified.json')
    obs=load(source/'observation.json')
    require(row['installed']==obs['verification'] and row['installed']['matched']==9115 and
            row['post']['product']==row['installed']['product'] and
            row['installed']['product']['install_generation']==number and
            row['post']['executable']==EXE and row['make_tool']==MAKE,'registration')
    require(row['clone']['source_sha256']==row['clone']['clone_sha256']==obs['disk_sha256']
            ==digest(disk(source)),'disk lineage')
    require(obs['log_sha256']==digest(source/'serial.log'),'installation trace')
    lines=(source/'serial.log').read_text(errors='replace').splitlines()
    summary=[s for s in lines if s.startswith(('M7_DESKTOP_READY','M8_CPL3_CREATED','M8_JOB_'))]
    check_trace('install',lines,summary,PIN['build'],[1,2])
    report=load(folder/'accepted.json')
    require(report['token']==token,'identity')
    for key,exit_ok,expected in [('named',True,1),('broken',False,0),('restored',True,1)]:
        cmd=report[key]
        text=(folder/(key+'.log')).read_text(errors='replace')
        require(cmd['no_regeneration'] and (cmd['exit']==0)==exit_ok and
                text.splitlines().count(token)==cmd['output_count']==expected and
                'Makefile2' in text and 'build.make' in text and
                ('H10-invalid-operation' in text)==(not exit_ok),'build trace '+key)
    with disk(folder).open('rb') as f:
        _,entries=catalog(f)
        old=reject(lambda:fresh(entries),'existing output directory')
    return dict(token=token,old=old,files=len(row['exported']),child=row['child'],
                generation=number,source=obs['disk_sha256'],final=row['final_sha256'])


def compare(root,recovered_install):
    media()
    require(load(root/'pin.json')==PIN,'pin')
    base=load(root/'base/base.json')
    require(base==load(root/'install/result.json')['inputs'] and base['disk']==digest(disk(root/'base'))
            and base['msi']==CMAKE_SHA and base['iso']==PIN['iso'],'base')
    install=(root/'base/install.log').read_text(encoding='utf8')
    require('ENGINE_OS_KERNEL_ENTRY build='+PIN['build'] in install and 'M6_INSTALL_PASS' in install,
            'OS install')
    a=check(root/'fresh',root/'install',1)
    b=check(root/'recovered',recovered_install,2)
    require(a['token']!=b['token'] and a['source']!=b['source'],'same input')
    for row,other in [(a,'recovered'),(b,'fresh')]:
        tree=root/other/'tree'
        row['other_tree']=reject(lambda:project_files(row['token'],(tree/'Makefile').read_bytes(),
                                (tree/'CMakeCache.txt').read_bytes()),row['token']+'Target rule')
    save(root/'comparison.json',dict(fresh=a,recovered=b))
    print(a,b)


if __name__=='__main__':
    compare(*map(Path,sys.argv[1:]))
