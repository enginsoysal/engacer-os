"""Run from the target checkout. Inputs are staged only on a disposable disk."""
from pathlib import Path
import sys,os,re,struct,shutil,json
from contextlib import contextmanager
w=Path(__file__).resolve().parent
os.environ['LOCALAPPDATA']=str(w)
sys.path.insert(0,str(Path('tests/m14').resolve()))
from h10_guest import *
from helper261204_baseline_qemu import files
import fixtures
import inspect
# Raise the host-side QMP handshake timeout before the initial greeting too.
guest_module=ui.q
connect=guest_module.connect
def patient_connect(*args):
    sock=connect(*args);sock.settimeout(45);return sock
guest_module.connect=patient_connect
down='/Users/Owner/Downloads'
apps='/Applications/Windows/'
def choose_product(g,p,root,roots):
    front(g,p)
    p.desktop(12208,True)
    entries=files.entries(g)
    pair=sorted(roots,key=lambda path:entries[path]['index'])
    p.desktop(12200+pair.index(root),True)

def install(g,p,label):
    p.drain();desktop.c.key(g,'esc');desktop.close_all(g,p);desktop.launch(g,p,'files',1)
    files.visit(g,p,down)
    at=len(g.log())
    files.double(g,p,files.item(g,p,label+'.msi'))
    g.wait('M8_CPL3_CREATED',at,60)
    g.wait('M8_JOB_DONE',at,90)
    p.drain()
    return task(g,p,12003,timeout=420)
def review(g,p):
    p.desktop(12304,True)
    assert desktop.c.flag(g,'picker12')==9
    p.desktop(54019,True)
    desktop.c.key(g,'ctrl','a')
    desktop.c.type_text(g,down)
    desktop.c.key(g,'ret')
    p.drain()
    choose_file(g,p,down+'/gamma.msi')
    p.desktop(54011,True)
    before=files.entries(g)
    result=task(g,p,12000)
    assert before==files.entries(g)
    return result
def observe(g,p,root,roots):
    choose_product(g,p,root,roots)
    p.desktop(12301,True)
    choose_file(g,p,root+'/probe.exe')
    at=len(g.log())
    result=task(g,p,54011)
    tail=g.log()[at:]
    assert tail.count('M142_ROOT_EXIT')==1 and 'code=0x0000000000000000' in tail,tail
    return result
def check_output(output,token,choice):
    got=re.findall(r'READ ([TC]) ([EV]) ([0-9a-f]{8})',output)
    want=[('T','V',f'{token:08x}'),('C','E','0000007e') if choice is None else ('C','V',f'{choice:08x}')]
    assert got==want,(got,want,output)
def check_storage(log):
    return [s for s in log.splitlines() if re.search(r'QUARANTIN|(?:code|error|status|errno)\W*(?:0x0*45d|1117)\b|ERROR_IO_DEVICE',s,re.I)]
@contextmanager
def boot(work,clone,out,name):
    print('boot',name,flush=True)
    vm=ui.guest(work/name,clone,media='installed',ready='M7_DESKTOP_READY',ram=512,extra=['-cpu','max,x2apic=off,rdrand=on'])
    ui.s.normal_boot(vm)
    assert not any('.iso' in s.lower() or 'blkdebug' in s for s in vm.args)
    save(out/(name+'-args.json'),vm.args)
    try:
        with vm as g:
            g.sock.settimeout(45)
            assert 'M7_DESKTOP_READY build='+PIN['build'] in g.log()
            p=ui.Pointer(g)
            try:yield g,p
            finally:shot(g,out,name)
    finally:
        if vm.serial.exists():
            serial=vm.serial.read_bytes()
            (out/(name+'.log')).write_bytes(serial)
            alarms=check_storage(serial.decode(errors='replace'))
            save(out/(name+'-1117.json'),alarms)
            assert not alarms,alarms
def pin(src):
    assert __debug__
    orig=load(src/'base.json')
    manifest=load(Path('dist/m14local-build-manifest.json'))
    PIN.update(iso=orig['iso'],build=manifest['build_id'])
    media()
    assert manifest['artifacts']['EngacerOS-M14LOCAL.iso']['sha256']==PIN['iso']
    assert all(digest(Path('dist')/k)==v['sha256'] for k,v in manifest['artifacts'].items() if k.endswith(('.map','.elf')))
    assert check_storage('M8_JOB_FAILED code=0x000000000000045d') and check_storage('error=1117') and check_storage('M45_AHCI_CONTROLLER_QUARANTINED')
    return orig
