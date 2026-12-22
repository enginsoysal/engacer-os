"""Observe X10 CMake installs on separate identical disks, without changing guest code."""
import ctypes as c
from datetime import datetime, timezone
import json
from pathlib import Path
import re
import sys
import time
import traceback

from h08_base import BUILD, MSI, CMAKE_SHA, ui, desktop, files, front, shot, require
from x10_clone import copy_sparse
from x10_disk import catalog, read
from x10_msi_reference import sha

def save(path,data):
    path.write_text(json.dumps(data,indent=2)+'\n',encoding='utf-8')

def now():
    return datetime.now(timezone.utc).isoformat()

def terminal(log):
    events = [s for s in log.splitlines() if s.startswith(('M8_CPL3_CREATED','M142_ROOT_EXIT','M8_JOB_'))]
    if len(events)!=3:
        return None
    created = re.fullmatch(r'M8_CPL3_CREATED command=0x0000000000000002 pid=(0x[0-9a-f]{16})',events[0])
    exited = re.fullmatch(r'M142_ROOT_EXIT pid=(0x[0-9a-f]{16}) code=(0x[0-9a-f]{16})',events[1])
    job = re.fullmatch(r'M8_JOB_(DONE|FAILED) code=(0x[0-9a-f]{16})',events[2])
    if not (created and exited and job and created[1]==exited[1] and exited[2]==job[2]):
        return None
    code=int(job[2],16)
    if (code==0)!=(job[1]=='DONE'):
        return None
    return dict(pid=int(created[1],16),code=code)

def monitor(g,out,at,report,sample=None):
    start=time.monotonic()
    report.update(start=now(),host_pid=g.process.pid)
    previous=None
    last=-30
    counters=(c.c_ulonglong*6)()
    get_io=c.windll.kernel32.GetProcessIoCounters
    get_io.argtypes=[c.c_void_p,c.POINTER(c.c_ulonglong)]
    with (out/'progress.jsonl').open('w',encoding='utf8') as fp:
        while True:
            elapsed=round(time.monotonic()-start,2)
            log=g.serial.read_bytes()[at:].decode(errors='replace')
            percentages=re.findall(r'^M8_PROGRESS percent=(0x[0-9a-f]+) ',log,re.M)
            quarantine=re.findall(r'^M45_AHCI_CONTROLLER_QUARANTINED status=(0x[0-9a-f]+)',log,re.M)
            result=terminal(log)
            percent=int(percentages[-1],16) if percentages else None
            if result or quarantine or elapsed-last>=15 or percent!=previous:
                io=list(counters) if get_io(int(g.process._handle),counters) else None
                entry=dict(utc=now(),elapsed=elapsed,percent=percent,staging_messages=log.count(
                    'Staging and checking original application files.'),quarantine=quarantine,
                    host_io=io,terminal=result)
                print(json.dumps(entry),file=fp,flush=True)
                if sample:
                    sample(g,out,elapsed)
                previous,last=percent,elapsed
            if result:
                report.update(result=result,finish=now(),elapsed=elapsed,quarantine=quarantine)
                save(out/'result.json',report)
                return
            require(g.process.poll() is None,'QEMU stopped without terminal status')
            if elapsed>5400:
                raise TimeoutError('observer time budget')
            if re.search(r'^M8_JOB_.*\n',log,re.M):
                raise ValueError('inconsistent guest job trace')
            time.sleep(1)

def run(base,out,peers,diagnostic=None,build=BUILD):
    out.mkdir(parents=True,exist_ok=False)
    desktop.c.OUT=out
    info=json.loads((base/'base.json').read_bytes())
    require(info['msi']==CMAKE_SHA and info['iso']==sha(Path('dist/EngacerOS-M14LOCAL.iso').read_bytes()),
            'different input')
    work,disk,proof=copy_sparse(Path((base/'disk').read_text()),'h08-trial')
    require(info['disk']==proof['clone_sha256'],'different disk')
    (out/'disk').write_text(str(disk))
    report=dict(inputs=info,clone=proof,boot=now(),peers=peers,result=None)
    save(out/'result.json',report)
    with disk.open('rb') as f:
        _,entries=catalog(f)
        require(sha(read(f,entries[MSI]))==CMAKE_SHA,'MSI changed')
    vm=ui.guest(work/'app',disk,media='installed',ready='M7_DESKTOP_READY',ram=512,
                extra=['-cpu','max,x2apic=off,rdrand=on'],
                **(diagnostic.options if diagnostic else {}))
    ui.s.normal_boot(vm)
    if hasattr(diagnostic,'configure'):
        diagnostic.configure(vm)
    require(not any('.iso' in s.lower() for s in vm.args),'unexpected ISO')
    save(out/'args.json',vm.args)
    try:
        with vm as g:
            g.sock.settimeout(45)
            require('M7_DESKTOP_READY build='+build in g.log(),'wrong boot')
            p=ui.Pointer(g)
            front(g,p)
            desktop.close_all(g,p)
            desktop.launch(g,p,'files',1)
            files.visit(g,p,MSI.rsplit('/',1)[0])
            at=len(g.log())
            files.double(g,p,files.item(g,p,Path(MSI).name))
            g.wait('M8_JOB_DONE',at,600)
            p.drain()
            require(12003 in [r[5] for r in files.controls(g)],'missing install action')
            shot(g,out,'review')
            (out/'ready').write_text(now())
            deadline=time.monotonic()+900
            while any(not (out.parent/peer/'ready').exists() for peer in peers):
                if time.monotonic()>deadline:
                    raise TimeoutError('peer not ready')
                time.sleep(.25)
            if diagnostic:
                diagnostic.capture(g,out,'before')
            at=g.serial.stat().st_size
            report['install_offset']=at
            report['clicked']=now()
            save(out/'result.json',report)
            try:
                p.desktop(12003,True,settle=False)
            except TimeoutError:
                require(b'M8_CPL3_CREATED' in g.serial.read_bytes()[at:],'click timeout')
                report['pointer_timeout']=True
            monitor(g,out,at,report,getattr(diagnostic,'sample',None))
            if diagnostic:
                diagnostic.capture(g,out,'after')
            raw=ui.memory(g,ui.symbol('info8',installed=True)[0],496+16384)
            report['message']=raw[304:496].split(b'\0')[0].decode(errors='replace')
            report['output']=raw[496:].split(b'\0')[0].decode(errors='replace')
            shot(g,out,'end')
    except Exception:
        report['observer_error']=traceback.format_exc()
        raise
    finally:
        if vm.serial.exists():
            (out/'serial.log').write_bytes(vm.serial.read_bytes())
        report['closed']=now()
        save(out/'result.json',report)
        print(out.name,report['result'],flush=True)

if __name__=='__main__':
    require(__debug__,'enable assertions')
    run(Path(sys.argv[1]).resolve(),Path(sys.argv[2]).resolve(),sys.argv[3:])
