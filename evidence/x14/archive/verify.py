"""Offline consistency checks for the recorded X14B trial. Does not launch QEMU."""
import hashlib,io,json,re,sys,zipfile
from pathlib import Path
from copy import deepcopy
sha=lambda b:hashlib.sha256(b).hexdigest()
SEVEN='6dc822569e777d9a3ecd5ffcbc22b55600af87e6c5d9810a64e8566cf5a4af9f'
def need(condition,reason):
    if not condition:raise ValueError(reason)
def monitor(log):
    return re.findall(r'QUARANTIN|(?:code|error|status|errno)\W*(?:0x0*45d|1117)\b|ERROR_IO_DEVICE',log,re.I)
def inspect(folder):
    def get(file):return (folder/file).read_bytes()
    def load(file):return json.loads(get(file+'.json'))
    data=load('cases')
    pin=data['pin']
    source=load('source')
    record=load('result')
    need(pin==source['pin']==record['pin'],'pins')
    need(source['proof']['source_sha256']==source['proof']['clone_sha256']==record['original'],'base clone')
    ref=load('original')
    need(load('installed')=={n:{k:v[k] for k in ('size','sha256')} for n,v in ref['files'].items()} and len(ref['files'])==106,'MSI selected payload digests')
    images=load('images')
    need(data['msi_sha256']==ref['sha256']==SEVEN,'MSI')
    need(set(images)=={'7zFM.exe','7zG.exe','7z.dll'},'mapped binaries')
    for name,val in images.items():
        need(all(val[k]==ref['files'][name][k] for k in ('size','sha256')),name+' payload')
    phases=list(data['inputs'])
    need(phases==['store','deflate','crc','broken'],'all cases')
    logs={k:get(k+'.log').decode(errors='replace') for k in ['install']+phases}
    consoles={k:get(k+'.txt').decode(errors='replace').replace('\r\n','\n') for k in phases}
    snapshots={k:load(k+'-after') for k in phases}
    tree={f.relative_to(folder/'exported').as_posix():f.read_bytes() for f in (folder/'exported').rglob('*') if f.is_file()}
    def check(logs,consoles,snapshots,tree):
        for k,s in logs.items():
            need('M7_DESKTOP_READY build='+pin['build'] in s,k+' guest build')
            need(not monitor(s),k+' storage')
            need(load(k+'-1117')==[],k+' alarms')
            need('M8_JOB_FAILED' not in s and 'KERNEL_PANIC' not in s,k+' failed job')
        need(re.findall('M8_JOB_DONE code=(0x[0-9a-f]+)',logs['install'])==['0x0000000000000000']*2,'MSI exit')
        need(re.findall('M8_CPL3_CREATED command=(0x[0-9a-f]+)',logs['install'])==['0x0000000000000001','0x0000000000000002'],'MSI jobs')
        before=None;expected={};events={}
        for k in phases:
            leaf=data['inputs'][k]
            raw=get(leaf)
            text=consoles[k]
            need(set(re.findall(r'^PE source path: (.*)$',text,re.M))=={ref['root']+'/'+n for n in images},k+' paths')
            for n,row in images.items():
                need(re.findall(r'Mapped PE image: '+re.escape(n)+r' bytes=\d+ source-fnv32=(\d+)',text)==[str(row['fnv'])],k+' '+n)
            log=logs[k]
            children=re.findall('M142_CHILD_CREATED command=0x0*3 pid=(0x[0-9a-f]+)',log)
            exits=re.findall('M142_CHILD_EXIT pid=(0x[0-9a-f]+) code=(0x[0-9a-f]+)',log)
            need(len(children)==len(exits)==1 and children[0]==exits[0][0],k+' child')
            code=int(exits[0][1],16)
            need(any(v['visible'] and v['class_name']=='7-Zip::FM' for v in load(k+'-windows')),k+' parent')
            need('M142_ROOT_EXIT' not in log,k+' parent exit')
            need(load(k+'-dialog')['dialog']['title']=='Extract : C:\\Users\\Owner\\Documents\\'+leaf,k+' dialog')
            initial=load(k+'-before')
            need(before is None or before==initial,k+' restart')
            after=snapshots[k]
            need(initial.get(leaf)==sha(raw) and all(t in after and after[t]==v for t,v in initial.items()),k+' originals')
            added={t:after[t] for t in after.keys()-initial.keys() if after[t] is not None}
            prefix=leaf[:-4]+'/'
            before=after
            if k=='broken':
                need(code!=0 and not added,'truncation')
                need(not zipfile.is_zipfile(io.BytesIO(raw)),'bad control')
                events[k]=dict(exit=code,handler_failure='Unsupported C++ language handler' in text)
                continue
            if k=='crc':
                original=get(data['inputs']['store'])
                need(raw==original[:51]+bytes([original[51]^64])+original[52:],'CRC mutation')
                with zipfile.ZipFile(io.BytesIO(raw)) as z:
                    need(z.testzip()=='readme.txt','CRC detection')
                need(code==2 and 'Unsupported C++' not in text,'CRC child exit')
                need(all(path.startswith(prefix) for path in added),'CRC destination')
                with zipfile.ZipFile(io.BytesIO(original)) as z:
                    intact={prefix+n:z.read(n) for n in z.namelist()}
                actual={name:tree[name] for name in tree if name.startswith(prefix)}
                need(added=={t:sha(v) for t,v in actual.items()},'CRC capture')
                diffs=dict(changed=sorted(t for t,v in intact.items() if actual.get(t)!=v),unexpected=sorted(actual.keys()-intact.keys()))
                need(diffs==load('crc-differences'),'CRC differences')
                need(not diffs['unexpected'] and diffs['changed'],'CRC control')
                expected.update(actual)
                events[k]=dict(exit=code,retained=len(added),**diffs)
                continue
            with zipfile.ZipFile(io.BytesIO(raw)) as z:
                need(z.testzip() is None,k+' CRC')
                need(all(v.compress_type=={'store':0,'deflate':8}[k] for v in z.infolist()),k+' compression')
                want={prefix+n:z.read(n) for n in z.namelist()}
            need(len(want)==5 and code==0 and 'Unsupported C++' not in text,k+' exit')
            need(added=={t:sha(v) for t,v in want.items()},k+' digests')
            expected.update(want)
            events[k]=dict(exit=code,files=len(want),bytes=sum(map(len,want.values())))
        need(tree==expected,'byte comparison')
        return events
    observed=[logs,consoles,snapshots,tree]
    good=check(*observed)
    changes={}
    def change(n,k,v):
        x=deepcopy(observed);x[n][k]=v;return x
    name=next(n for n in tree if n.startswith(data['inputs']['store'][:-4]+'/'))
    for label,obs in [
        ('wrong byte',change(3,name,tree[name][:-1]+bytes([tree[name][-1]^1]))),
        ('fabricated storage success',change(0,'store',logs['store']+'\nM8_JOB_FAILED code=0x000000000000045d\n')),
        ('extra output',change(2,'deflate',{**snapshots['deflate'],'extra.bin':sha(b'X')})),
        ('different mapped DLL',change(1,'store',consoles['store'].replace('7z.dll','other.dll'))),
        ('missing child exit',change(0,'store',logs['store'].replace('M142_CHILD_EXIT','ABSENT')))]:
        try:check(*obs)
        except ValueError as exc:changes[label]=str(exc)
        else:raise ValueError('mutation accepted '+label)
    return dict(pin=pin,cases=good,rejected=changes)
if __name__=='__main__':print(json.dumps(inspect(Path(sys.argv[1])),indent=2))

