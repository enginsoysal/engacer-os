"""H10: install on pinned media, cold boot an owned clone and export guest output."""
import secrets
import sys
from pathlib import Path, PureWindowsPath
import h08_base
import h08_read
from h09b import load, disk, digest, reference, CMAKE_SHA, copy_sparse, require, save, run
from h08_trial import sha, catalog, read, ui, front, desktop, shot
from helper261204_baseline_qemu import task, choose_file
from fixture1 import StoppedDisk, library
from x10_caller import compile_driver
from x10_controls import generation, check_trace
from x10_project import project_files
from x10_disk import verify_install

PIN={'build':'55985a0106f3af52e76fa1df074175e8',
     'iso':'74d62c2068b41a4235c997ec3478fec02fbaf062e69d571c00e704362f99f105'}
MAKE='871a26336889f43cb0b980a2d175f029e2e49958870976f7fd262218673c99d2'
EXE='0c723a8c556113b61cc6b764cfce999783c6a9e4e6f2fd91e45576c58429d392'
SOURCE='/Users/Owner/Documents/fixture'
OUTPUT='/Users/Owner/Documents/result'


def media():
    require(digest(Path('dist/EngacerOS-M14LOCAL.iso'))==PIN['iso'] and
            load(Path('dist/m14local-build-manifest.json'))['build_id']==PIN['build'],'media')


def install(out,package):
    media()
    out.mkdir()
    save(out/'pin.json',PIN)
    h08_base.main(out/'base',package,PIN['build'],PIN['iso'])
    run(out/'base',out/'install',[],build=PIN['build'])
    h08_read.inspect(out/'install',reference(package,CMAKE_SHA),PIN['build'])
    require(load(out/'install/observation.json')['verification']['matched']==9115,'incomplete')


def fresh(entries):
    prefix=OUTPUT.casefold()
    require(not any(k.casefold()==prefix or k.casefold().startswith(prefix+'/') for k in entries),
            'existing output directory')


def guest(source,out,package,make):
    media()
    out.mkdir()
    desktop.c.OUT=out
    obs=load(source/'observation.json')
    result=load(source/'result.json')
    require(result['inputs']['iso']==PIN['iso'] and obs['serial_terminal']['code']==0 and
            not obs['quarantine'] and obs['msi_unchanged'],'install')
    ref=reference(package,CMAKE_SHA)
    identity=verify_install(disk(source),ref)
    require(identity==obs['verification'] and identity['matched']==9115 and
            identity['executable']==EXE,'registration or original executable')
    root=ref['root']
    work,clone,proof=copy_sparse(disk(source),'h10')
    require(proof['clone_sha256']==proof['source_sha256']==obs['disk_sha256'] and
            clone.resolve()!=disk(source).resolve(),'clone')
    (out/'disk').write_text(str(clone))
    with clone.open('rb') as f:
        _,entries=catalog(f)
        fresh(entries)
        require(not any(k==SOURCE or k.startswith(SOURCE+'/') for k in entries),'fixture exists')
    token='Probe'+secrets.token_hex(8)
    project=('cmake_minimum_required(VERSION 3.20)\nproject('+token+' LANGUAGES NONE)\n'
             'add_custom_target('+token+'Target ALL COMMAND "${CMAKE_COMMAND}" -E echo '+token+')\n')
    driver=compile_driver()
    tool=make.read_bytes()
    require(sha(tool)==MAKE,'wrong Make')
    extra={root+'/driver.exe':driver,root+'/mingw32-make.exe':tool,
           SOURCE+'/CMakeLists.txt':project.encode()}
    require(not entries.keys() & extra.keys(),'tool collision')
    vol=StoppedDisk(clone,library())
    try:
        vol.mkdir(SOURCE)
        for k,data in extra.items():
            vol.put(k,data)
    finally:
        vol.close()
    with clone.open('rb') as f:
        _,prepared=catalog(f)
        fresh(prepared)
        require(set(prepared)==set(entries)|{SOURCE}|set(extra) and
                all(prepared[k]==v for k,v in entries.items()) and
                all(read(f,prepared[k])==v for k,v in extra.items()),'staging')
    row=dict(media=PIN,clone=proof,installed=identity,project=project,caller=sha(driver),
             make_tool=sha(tool),prepared_sha256=digest(clone),pre_entries=len(prepared))
    save(out/'input.json',row)
    (out/'CMakeLists.txt').write_bytes(project.encode())
    vm=ui.guest(work/'app',clone,media='installed',ready='M7_DESKTOP_READY',ram=512,
                extra=['-cpu','max,x2apic=off,rdrand=on'])
    ui.s.normal_boot(vm)
    require(not any('.iso' in s.lower() or 'blkdebug' in s for s in vm.args),'boot media')
    save(out/'args.json',vm.args)
    try:
        with vm as g:
            g.sock.settimeout(45)
            p=ui.Pointer(g)
            front(g,p)
            for button in (12208,12200,12301):
                p.desktop(button,True)
            choose_file(g,p,root+'/driver.exe')
            try:
                row['output']=task(g,p,54011,timeout=600)
                save(out/'execution.json',row)
            finally:
                shot(g,out,'cold')
    finally:
        if vm.serial.exists():
            (out/'serial.log').write_bytes(vm.serial.read_bytes())
    lines=(out/'serial.log').read_text(errors='replace').splitlines()
    summary=[s for s in lines if s.startswith(('M7_DESKTOP_READY','M8_CPL3_CREATED','M8_JOB_'))]
    row['child']=check_trace('generate',lines,summary,PIN['build'],[3],child=True)
    require(generation(row)==token,'token')
    tree=out/'tree'
    tree.mkdir()
    with clone.open('rb') as f:
        _,entries=catalog(f)
        require(all(read(f,entries[k])==v for k,v in extra.items()),'changed input')
        exported={}
        for path,entry in entries.items():
            if not path.startswith(OUTPUT+'/'):
                continue
            name=path[len(OUTPUT)+1:]
            require(all(part not in ('','.','..') and not part.endswith(('.', ' ')) and
                        not PureWindowsPath(part).is_reserved() and ':' not in part and
                        '\\' not in part for part in name.split('/')),'invalid output path')
            dest=tree/name
            if entry[3]==2:
                dest.mkdir(parents=True,exist_ok=True)
                continue
            data=read(f,entry)
            dest.parent.mkdir(parents=True,exist_ok=True)
            with dest.open('xb') as fp:
                fp.write(data)
            exported[name]=sha(data)
    project_files(token,(tree/'Makefile').read_bytes(),(tree/'CMakeCache.txt').read_bytes())
    post=verify_install(clone,ref)
    require(post['product']==identity['product'] and post['executable']==EXE,'changed product')
    require(digest(disk(source))==obs['disk_sha256'],'original disk changed')
    row.update(exported=exported,post=post,final_sha256=digest(clone),serial=digest(out/'serial.log'))
    save(out/'verified.json',row)
    print(token,len(exported),row['child'])


if __name__=='__main__':
    require(__debug__,'enable checks')
    if sys.argv[1]=='install':
        install(*map(Path,sys.argv[2:]))
    elif sys.argv[1]=='generate':
        guest(*map(Path,sys.argv[2:]))
    else:
        raise ValueError('install or generate')
