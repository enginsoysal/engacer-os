"""Run the fixed H07 inventory on a clean export. Python 3.12, Windows x64."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import runpy
import subprocess
import sys
import tempfile
import time
import zipfile

ROOT = Path(__file__).resolve().parents[2]
# Name, completion marker, one changed expectation and its required failure.
CASES = [
('write_readback_audit','"ordinary_format_passed": true','trial.lost != 1','trial.lost != 2',"AssertionError: ('primary boot sector', 1, 1)"),
('x10_volume','final partial group persisted',"fetch(mount())==original,'lost original'","fetch(mount())!=original,'lost original'",'AssertionError: lost original'),
('argv148_host','"difference_count": 0','if actual!=expected:', 'if actual==expected:', '"difference_count": 10472,'),
('condition147_host','PASS MSI condition', "('2>1',1)", "('2>1',0)", "AssertionError: ('2>1', 0, 1)"),
('shutdown2612161_detector_host','"valid-vmware-sized-dsdt": null','check("valid-s5", None)','check("valid-s5", "invalid")',"AssertionError: ('valid-s5', None, 'invalid')"),
('atom147_host','PASS global atom','check(own>=0xc000)','check(own<0xc000)','AssertionError'),
('codepage147_host','PASS own codec','€','£','AssertionError: codec check 1794 failed'),
('dependency_graph1412_host','Dependency graph traversal passed','assert(verify() == 14001 && !failures && !resolutions);','if(verify()!=0)return 71;', 'exit status 71.'),
('device_generation1413_host','PASS Windows device','++stored_generation;\n    assert(dispatch(W8_SYS_GPU1413,W8_GPU_CLEAR1413,17,0xff123456,0,0) == -5);','++stored_generation;\n    if(dispatch(W8_SYS_GPU1413,W8_GPU_CLEAR1413,17,0xff123456,0,0)!=0)return 72;','exit status 72.'),
('dib144_host','original bitmap/icon resources','reference.size==(info.width,info.height)','reference.size==(info.width+1,info.height)','AssertionError'),
('dll_scope1410_host','Secondary DLL mapping','assert(!dependency_path_owned141(APP_B "/System/System32/shared.dll"));','if(!dependency_path_owned141(APP_B "/System/System32/shared.dll"))return 73;', 'exit status 73.'),
('generation1410_host','stale=0 current=1','if(stale!=0||fresh!=1)','if(stale!=1||fresh!=1)','exit status 21.'),
('helper_paths147_host','"passed": true',"native=='/System/Windows/Tools/'+name","native=='/System/Windows/Wrong/'+name",'AssertionError'),
('mapping1410_scope_host','app_scope_lookup','CHECK(create(&r,&out,1)==-2);','CHECK(create(&r,&out,1)==0);','Failed line'),
('msi_command1412_host','MSI command parsing passed','assert(command.quiet && command.no_restart && command.property_count == 2);','if(command.property_count!=3)return 74;','exit status 74.'),
('path143_host','"passed": true','custom=ambiguous)[0]==123','custom=ambiguous)[0]==0','AssertionError'),
('process1410_scope_host','Same-owner process query','open_process148(12,0x1000,0)!=-5','open_process148(12,0x1000,0)!=0','exit status 2.'),
('queue144_host','"randomized_steps":','lib.count144()==len(reference)','lib.count144()==len(reference)+1',"AssertionError: (0, 'count')"),
('registry1410_scope_host','registry own=0 foreign=-1','if(foreign!=-1)','if(foreign!=0)','exit status 15.'),
('resource144_host','"originals":','(directory+data_entry,data,size,language);resources','(directory+data_entry,data,size+1,language);resources','AssertionError'),
('stream147_host','PASS native storage stream','pattern=bytes((j*37+19)','pattern=bytes((j*37+20)','AssertionError: raw byte mismatch'),
('transaction147_host','PASS transaction admission','check(good,1);check(make(),1)','check(good,0);check(make(),1)','AssertionError: (0,'),
]


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def observe(path):
    # Record freshly produced native artifacts, including otherwise silent EXEs.
    seen = set()
    def audit(event, args):
        if event == 'subprocess.Popen':
            cmd = args[1]
            first = cmd.split('"')[1] if cmd.startswith('"') else cmd.split()[0]
            artifact = Path(args[0] or first)
            if artifact.suffix.lower() != '.exe':
                return
            kind = 'exe'
        elif event == 'ctypes.dlsym':
            artifact = Path(args[0]._name or '')
            if artifact.suffix.lower() != '.dll':
                return
            kind = 'dll'
        else:
            return
        if artifact not in seen and artifact.is_file() and artifact.resolve().is_relative_to(temp):
            seen.add(artifact)
            print('H07_NATIVE', kind, artifact.name, digest(artifact), flush=True)
    temp = Path(tempfile.gettempdir()).resolve()
    sys.addaudithook(audit)
    sys.path.insert(0, str(path.parent))
    sys.argv = [str(path)]
    runpy.run_path(str(path), run_name='__main__')
    print('H07_RETURNED', path.stem)


def run_case(root, out, case, mutate):
    name, marker, old, new, reason = case
    p = root/'tests'/('m71' if name == 'write_readback_audit' else 'm14')/(name+'.py')
    row = dict(name=name, mutated=mutate, status='missing')
    if not p.is_file():
        return row
    raw = p.read_bytes()
    row['original'] = digest(p)
    if mutate:
        row.update(original_expectation=old, replacement=new, expected_error=reason)
        if raw.count(old.encode()) != 1:
            return dict(row, status='mutation unavailable')
        p.write_bytes(raw.replace(old.encode(), new.encode()))
    try:
        row['executed'] = digest(p)
        start = time.monotonic()
        result = subprocess.run([sys.executable,'-B','-u',__file__,'--observe',str(p)],
                                cwd=root, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                timeout=240, env=dict(os.environ,PYTHONIOENCODING='utf8',PYTHONOPTIMIZE='0',
                                                      TEMP=str(root),TMP=str(root),TMPDIR=str(root)))
        row.update(seconds=round(time.monotonic()-start,3), exitcode=result.returncode)
        log = out/(name+'.txt')
        log.write_bytes(result.stdout)
        text = result.stdout.decode('utf8',errors='replace')
        native = [s for s in text.splitlines() if s.startswith('H07_NATIVE ')]
        row.update(log_sha256=digest(log), native=native)
        if not native and result.returncode == 0:
            row['status'] = 'skipped'
        elif not native:
            row['status'] = 'no native evidence'
        elif result.returncode:
            hit = reason in text
            if reason == 'AssertionError':
                hit = text.rstrip().endswith(reason) and new in text
            row['status'] = 'rejected' if mutate and hit and result.returncode == 1 else 'failed'
        elif 'H07_RETURNED '+name not in text or marker not in text:
            row['status'] = 'incomplete'
        else:
            row['status'] = 'escaped' if mutate else 'passed'
        return row
    finally:
        if mutate:
            p.write_bytes(raw)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('out',type=Path)
    parser.add_argument('--mutate',choices=['all']+[c[0] for c in CASES])
    args = parser.parse_args()
    out = args.out.resolve()
    out.mkdir(parents=True,exist_ok=False)
    if len(set(c[0] for c in CASES)) != 22 or len(CASES)!=22:
        raise RuntimeError('invalid H07 inventory')
    commit = subprocess.check_output(['git','rev-parse','HEAD'],cwd=ROOT,text=True).strip()
    rows = []
    summary = dict(commit=commit,runner=digest(Path(__file__)),python=sys.version,mode=args.mutate,
                   expected=22,passed=False,tests=rows)
    with tempfile.TemporaryDirectory(prefix='h07-') as tmp:
        root=Path(tmp).resolve()
        z=root/'inputs.zip'
        subprocess.run(['git','archive','--format=zip','-o',str(z),commit,'kernel','user','runtime',
                        'include','tests','tools','boot','docs/roadmap','third_party/7zip/7z2606-x64.msi'],
                       cwd=ROOT,check=True)
        with zipfile.ZipFile(z) as archive:
            archive.extractall(root)
        for case in CASES:
            try:
                row=run_case(root,out,case,args.mutate in ('all',case[0]))
            except Exception as exc:
                row=dict(name=case[0],status='observer error',error=repr(exc))
            rows.append(row)
            print(case[0],row['status'],flush=True)
            (out/'suite.json').write_text(json.dumps(summary,indent=2))
    summary['missing']=[r['name'] for r in rows if r['status']=='missing']
    summary['skipped']=[r['name'] for r in rows if r['status']=='skipped']
    summary['passed']=len(rows)==22 and all(r['status']=='passed' for r in rows)
    (out/'suite.json').write_text(json.dumps(summary,indent=2))
    return 0 if summary['passed'] else 1


if __name__=='__main__':
    if sys.argv[1:2]==['--observe']:
        observe(Path(sys.argv[2]))
    else:
        sys.exit(main())
