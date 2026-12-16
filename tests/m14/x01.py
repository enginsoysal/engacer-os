"""X01. Run original tools on an isolated stock disk. Never modify an executable."""
import hashlib
import json
import os
from pathlib import Path
import secrets
import re
import struct
import subprocess
import sys
import time
import zipfile

os.environ['ENGACER12_IMAGE'] = 'EngacerOS-M14LOCAL'
sys.path[:0] = [str(Path.cwd() / 'tests/m14')]
from local_build import verify, require, digest, ROOT
from helper261204_baseline_qemu import A, StoppedDisk, library, front, choose_file, task, ui, files
from lumen_qemu import install, shot
from m1 import command, pinned_tools

out = Path(os.environ['X01']).resolve()
out.mkdir(parents=True, exist_ok=True)
media = verify()


def save(name, value):
    (out / name).write_bytes((json.dumps(value, indent=2) + '\n').encode())


def boot(work, disk, name):
    vm = ui.guest(work / name, disk, media='installed', ready='M7_DESKTOP_READY', ram=512)
    ui.s.normal_boot(vm)
    require(not any('.iso' in a.lower() or a == '-cdrom' for a in vm.args), 'ISO attached')
    return vm


def ready(g):
    log = g.log()
    require('M7_DESKTOP_READY build=' + media['build_id'] in log and 'M6_INSTALLED_VOLUME' in log
            and 'M6_WIZARD_READY' not in log, 'Wrong boot')
    return [s for s in log.splitlines() if 'M7_DESKTOP_READY' in s or 'M6_INSTALLED_VOLUME' in s]


def setup():
    work = ui.q.new_work('x01')
    disk = ui.q.sparse_disk(work / 'owned.img', 2 * 1024**3)
    report = dict(media)
    install(work, disk, out, report)
    (out / 'work').write_text(str(work))
    with boot(work, disk, 'catalog') as g:
        report['boot'] = ready(g)
        p = ui.Pointer(g)
        front(g, p)
        p.desktop(12001, True)
        task(g, p, 12003, timeout=600)
        require(A + '/product.bin' in files.entries(g), 'Product missing')
        shot(g, out, '06-7zip')
    report['installed_7z_sha256'] = digest(ui.s.s.document(disk, A + '/7z.exe', 8*1024**2))
    save('install.json', report)


if not __debug__:
    raise RuntimeError('Assertions required by VM library')
if sys.argv[1:] == ['setup']:
    setup()
    sys.exit()

from pe_fingerprint import fingerprint
from tempfile import TemporaryDirectory
import sqlite3

BASE = 'C:\\Program Files\\7-Zip\\'
GO = 'go1.27.5.windows-amd64.zip'
SQL = 'sqlite-tools-win-x64-3540100.zip'


def launcher(name, args, tools):
    with TemporaryDirectory() as tmp:
        d = Path(tmp)
        imports = 'CreateProcessW WaitForSingleObject GetExitCodeProcess CloseHandle GetLastError ExitProcess CreatePipe SetHandleInformation ReadFile WriteFile GetStdHandle'
        (d/'k.def').write_text('LIBRARY kernel32.dll\nEXPORTS\n' + imports.replace(' ', '\n') + '\n')
        command([tools['lld-link'], '/lib', '/machine:x64', '/def:'+str(d/'k.def'), '/out:'+str(d/'k.lib')])
        def wide(s):
            return '{' + ','.join(map(str, map(ord, s))) + ',0}'
        exe = BASE + name
        cmd = subprocess.list2cmdline([exe, *args])
        (d/'startup-arguments.h').write_text('static const wchar_t executable[] = '+wide(exe)+';\nstatic wchar_t command[] = '+wide(cmd)+';\n')
        command([tools['clang'], '--target=x86_64-pc-windows-msvc', '-O2', '-ffreestanding', '-fno-builtin',
                 '-fno-stack-protector', '-mno-stack-arg-probe', '-DSTARTUP_ARGUMENTS',
                 '-I', d, '-c', ROOT/'tests/m14/original_sqldiff_launcher.c', '-o', d/'run.obj'])
        command([tools['lld-link'], '/nodefaultlib', '/timestamp:0', '/subsystem:console', '/manifest:no',
                 '/entry:entry', '/dynamicbase', '/fixed:no', '/out:'+str(d/'run.exe'), d/'run.obj', d/'k.lib'])
        return (d/'run.exe').read_bytes()


def invoke(g, p, name, label):
    p.desktop(12301,True)
    choose_file(g,p,A+'/'+name)
    mark = len(g.log())
    p.desktop(54011,True,settle=False)
    deadline=time.monotonic()+100
    while time.monotonic()<deadline:
        log=g.log()[mark:]
        if 'M8_JOB_DONE' in log or 'M8_JOB_FAILED' in log:
            break
        time.sleep(.15)
    else:
        raise TimeoutError(log[-600:])
    p.drain()
    raw=ui.memory(g,ui.symbol('info8',installed=True)[0],496+16384)
    state,_,code=struct.unpack_from('<III',raw)
    output=raw[496:].split(b'\0',1)[0].decode(errors='replace')
    msg=raw[304:496].split(b'\0',1)[0].decode(errors='replace')
    shot(g,out,label)
    return dict(state=state,code=code,message=msg,output=output,
                log=[s for s in log.splitlines() if any(k in s for k in ('M8_CPL3_CREATED','M142_CHILD_EXIT','M8_JOB_'))])


def matches(name, row, expected):
    _, mapped, result = row['output'].replace('Mapped original image: ', 'Mapped PE image: ').partition(row['marker'])
    exits = [line for line in row['log'] if line.startswith('M142_CHILD_EXIT ')]
    if not (mapped and row['state'] == 2 and row['code'] == 0 and len(exits) == 1
            and exits[0].endswith('code=0x0000000000000000')
            and any(s.startswith('M8_CPL3_CREATED ') for s in row['log'])):
        return False
    result = result.replace('\r', '')
    if name == '7z.exe':
        hashes = re.findall(r'(?m)^SHA256 for data: +([0-9a-fA-F]{64})$', result)
        return len(hashes) == 1 and bytes.fromhex(hashes[0]) == bytes.fromhex(expected)
    if name == 'sqlite3.exe':
        return re.findall(r'(?m)^\d+\|\d+\|\d+\|\d+$', result) == [expected]
    return result[result.find('package sample'):].strip() == expected


def run(n, seed, stage):
    work=Path((out/'work').read_text())
    disk=work/'owned.img'
    require(json.loads((out/'install.json').read_bytes())['media']==media['media'],'Wrong media')
    go=out/GO
    sql=out/SQL
    require(digest(go.read_bytes())=='d32fac0b088b92c35df5c230fd5e8a71f3b68c5196c5c53dd349cbcb989e1847','Go archive')
    require(hashlib.sha3_256(sql.read_bytes()).hexdigest()=='e171f3993a992edf076746926dd52b5e2ebfabaee38818e74987e1d8112ab987','SQLite archive')
    goexe=zipfile.ZipFile(go).read('go/bin/gofmt.exe')
    dbexe=zipfile.ZipFile(sql).read('sqlite3.exe')
    zexe=ui.s.s.document(disk,A+'/7z.exe',8*1024**2)
    require(digest(zexe)=='dc0493429fe28136fcb177a0e77c9875cbb3b0bff5f2f8eeba4df302e98cef76','7z.exe')
    src=f'package sample\nfunc sum{seed}(a,b int)int{{return a+b}}\n'.encode()
    with TemporaryDirectory() as tmp:
        host = Path(tmp)/'gofmt.exe'
        host.write_bytes(goexe)
        expected = subprocess.check_output([host], input=src, timeout=30).decode().replace('\r','').strip()
        require(expected != src.decode().strip() and seed in expected, 'Invalid host reference')
    extracted = subprocess.check_output([os.environ.get('SEVENZIP',r'C:\Program Files\7-Zip\7z.exe'),
                                        'x','-so', ROOT/'third_party/7zip/7z2606-x64.msi','_7z.exe'])
    require(extracted == zexe, 'Installed binary differs from MSI')
    with sqlite3.connect(':memory:') as db:
        db.execute('create table sample(value integer)')
        db.executemany('insert into sample values (?)',[(int(seed[i:i+4],16),) for i in range(0,16,4)])
        query='SELECT count(*),sum(value),min(value),max(value) FROM sample;'
        answer='|'.join(map(str,db.execute(query).fetchone()))
        data=db.serialize()
    cases=[('gofmt.exe',goexe,[BASE+'sample.go'],expected),
           ('sqlite3.exe',dbexe,['-batch','-bail',BASE+'sample.db',query],answer),
           ('7z.exe',zexe,['h','-scrcSHA256',BASE+'sample.go'],digest(src))]
    inputs={'sample.go':src,'sample.db':data,'gofmt.exe':goexe,'sqlite3.exe':dbexe}
    tools=pinned_tools()
    for i,(name,body,args,_) in enumerate(cases):
        inputs[f'xrun{i}.exe']=launcher(name,args,tools)
    if stage:
        vol=StoppedDisk(disk,library())
        try:
            for name,body in inputs.items():
                vol.put(A+'/'+name,body)
        finally:
            vol.close()
    for name,body in inputs.items():
        require(ui.s.s.document(disk,A+'/'+name,8*1024**2)==body,name)
    label='round'+n
    report=dict(seed=seed,staged=stage,media=media,files={k:digest(v) for k,v in inputs.items()},cases={})
    with boot(work,disk,label+'-'+secrets.token_hex(4)) as g:
        report['boot']=ready(g)
        p=ui.Pointer(g)
        front(g,p)
        p.desktop(12208,True)
        p.desktop(12200,True)
        for i in (1,2,0):
            name,body,args,expected=cases[i]
            row=invoke(g,p,f'xrun{i}.exe',label+'-'+name[:-4])
            pe=struct.unpack_from('<I',body,60)[0]
            require(struct.unpack_from('<H',body,pe+4)[0]==0x8664,'Expected x64')
            size=struct.unpack_from('<I',body,pe+24+56)[0]
            marker=f'Mapped PE image: {name} bytes={size} source-fnv32={fingerprint(body)}'
            row.update(sha256=digest(body),args=args,expected=expected,marker=marker)
            row['matched']=matches(name,row,expected)
            report['cases'][name]=row
            save(label+'.json',report)
            print(name,row['matched'],row['code'],row['output'][-350:],flush=True)
    require(all(v['matched'] for v in report['cases'].values()),'Unexpected execution result')


if sys.argv[1:] == ['test']:
    seed=secrets.token_hex(8)
    run('A',seed,True)
    run('B',seed,False)
    run('C',secrets.token_hex(8),True)
    first,second,third=[json.loads((out/f'round{key}.json').read_bytes()) for key in 'ABC']
    require(first['files']==second['files'],'Cold boot changed input files')
    for key in ('gofmt.exe','sqlite3.exe','xrun0.exe','xrun1.exe','xrun2.exe'):
        require(first['files'][key]==third['files'][key],key)
    controls={}
    for name,row in first['cases'].items():
        old=row['expected']
        require(old==second['cases'][name]['expected'],'Changed reference')
        new=third['cases'][name]
        require(not matches(name,new,old),'Stale output accepted')
        require(not matches(name,dict(new,output=''),new['expected']),'Empty output accepted')
        require(not matches(name,dict(new,code=1),new['expected']),'Failed exit accepted')
        controls[name]=['stale reference rejected','empty output rejected','failed exit rejected']
    require(media==verify(),'Media changed during test')
    save('controls.json', controls)
else:
    raise SystemExit('Use setup or test')
