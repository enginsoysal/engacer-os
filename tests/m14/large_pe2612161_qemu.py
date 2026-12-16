"""Standalone mapping and launch probes in an existing test application root. No MSI acceptance."""
import hashlib, json, os, sys, traceback
from pathlib import Path
os.environ.setdefault("ENGACER12_IMAGE","EngacerOS-M14R2612161IMPORTS")
sys.path.insert(0,"tests/m14")
from dll261205_qemu import A, ROOT, StoppedDisk, choose_file, desktop, files, front, install_system, library, task, ui
from helper261204_baseline_qemu import worker_output

exe=ROOT/'build/2612161-combined/otelcol_0.167.0_windows_x64-inspect/otelcol.exe'
data=exe.read_bytes()
assert hashlib.sha256(data).hexdigest()=='baa96b250f835dccca8a156298efc1d74f715ba385ecaffeb02491def196f552'
manifest=json.loads(ui.manifest_path12().read_text())
digest=hashlib.sha256(ui.iso_path12().read_bytes()).hexdigest()
assert digest==manifest['artifacts'][ui.IMAGE12+'.iso']['sha256']
work=ui.q.new_work('m2612161-msi-imports')
out=ROOT/'build/2612161-combined'/('imports-'+work.name)
out.mkdir(parents=True)
desktop.c.OUT=out
disk=ui.q.sparse_disk(work/'owned.img',2*1024**3)
report=dict(scope=__doc__,iso_sha256=digest,build_id=manifest['build_id'],image_sha256=hashlib.sha256(data).hexdigest(),passed=False)
print(work,out,flush=True)
path='/Users/Owner/Downloads/otelcol.exe'
bad='/Users/Owner/Downloads/truncated.exe'
try:
    from generation1410_probe_build import build
    import secrets
    key=secrets.randbits(60)+2**61
    probe=build(out,source=ROOT/'tests/m14/large_pe2612161.c',extra_flags=['-DKEY='+str(key)+'ULL'],kernel_exports='GetNativeSystemInfo GetSystemTimes GetComputerNameExW CreateThread SuspendThread ResumeThread DuplicateHandle GetThreadId VirtualAlloc VirtualFree LoadLibraryExW GetProcAddress GetProcessPriorityBoost SetProcessPriorityBoost WerGetFlags WerSetFlags CreateWaitableTimerA CreateWaitableTimerExW SetWaitableTimer CreateIoCompletionPort PostQueuedCompletionStatus GetQueuedCompletionStatusEx GetQueuedCompletionStatus'.split())
    report['random_key']=key
    report['probe_sha256']=hashlib.sha256(probe.read_bytes()).hexdigest()
    install_system(work,disk,out)
    v=StoppedDisk(disk,library())
    try:
        v.put(path,data)
        v.put(bad,data[:4096])
    finally:v.close()
    guest=ui.guest(work/'inspect',disk,media='installed',ready='M7_DESKTOP_READY',ram=512)
    ui.s.normal_boot(guest)
    with guest as g:
        assert 'M7_DESKTOP_READY build='+manifest['build_id'] in g.log()
        p=ui.Pointer(g)
        for name,file in [('truncated',bad),('original',path)]:
            front(g,p)
            p.desktop(12012,True)
            p.desktop(54019,True)
            desktop.c.key(g,'ctrl','a')
            desktop.c.type_text(g,'/Users/Owner/Downloads')
            desktop.c.key(g,'ret')
            p.drain()
            choose_file(g,p,file)
            mark=len(g.log())
            try:
                output=task(g,p,54011,timeout=900)
                report[name]=dict(success=True,output=output)
            except AssertionError as error:
                assert 'M8_JOB_FAILED' in g.log()[mark:]
                report[name]=dict(success=False,error=str(error),output=worker_output(g))
            print(name,report[name],flush=True)
            p.drain()
            desktop.c.shot(g,name)
        front(g,p)
        p.desktop(12001,True)
        task(g,p,12003,timeout=600)
        report['control']=task(g,p,12005)
        assert '7-Zip' in report['control']
    v=StoppedDisk(disk,library())
    try:
        v.put(A+'/waits.exe',probe.read_bytes())
        v.put(A+'/otelcol.exe',data)
    finally:v.close()
    second=ui.guest(work/'launch',disk,media='installed',ready='M7_DESKTOP_READY',ram=512)
    report['launch_cpu']='max,x2apic=off,rdrand=on'
    second.args.extend(['-cpu',report['launch_cpu']])
    ui.s.normal_boot(second)
    with second as g:
        assert 'M7_DESKTOP_READY build='+manifest['build_id'] in g.log()
        p=ui.Pointer(g)
        for name in ['waits','otelcol']:
            front(g,p)
            p.desktop(12208,True)
            p.desktop(12200,True)
            p.desktop(12301,True)
            choose_file(g,p,A+'/'+name+'.exe')
            try:report[name]=task(g,p,54011,timeout=900)
            except AssertionError as error:
                report[name+'_error']=str(error)
                p.drain()
            print(name, report.get(name,report.get(name+'_error')),flush=True)
        assert 'x64 timer and completion checks passed' in report.get('waits','')
        assert not report['truncated']['success'] and report['original']['success']
        assert 'Mapped PE image:' in report['original']['output']
        report['mapping_and_wait_checks']=True
        assert 'otelcol_error' not in report and 'otelcol' in report
        report['passed']=True
except Exception:
    report['error']=traceback.format_exc()
    raise
finally:
    (out/'results.json').write_text(json.dumps(report,indent=2))
    print(report['passed'],flush=True)
