"""X36 review and temporary MSI staging on a diagnostic ISO."""
import re, json, hashlib,copy
from pathlib import Path
w=Path(__file__).resolve().parent
def read(n):return json.loads((w/n).read_text(encoding="utf-8-sig"))
def need(cond,msg):
    if not cond: raise ValueError(msg)
pin=read("pin.json")
f=read("firefox-vendor.json")
v=read("vendor-check.json")
base=read("base/base.json")
ref=read('reference.json')
guid='{1294A4C5-9977-480F-9497-C0EA1E630130}'
sp='/Data/Windows/InstallerStage'
gp='/Data/Windows/InstallGenerations'
tmp=sp+'/'+guid+'-1.tmp'
counter=gp+'/'+guid
expected_stream='a33f62ee551ff8308edee0eb4078a14e3190d6da230c735317b1f390662c1816'
blank=hashlib.sha256()
block=bytes(1<<20)
for _ in range(2048):blank.update(block)
need(blank.hexdigest()==base['empty'],'initial disk')
def verify(d,res):
    need(pin['commit']=='6046193f117346fd83f69ed40dd2b1815c40c733','revision')
    need(ref['product']==guid and ref['msi']==d['sha256'] and ref['stream']==expected_stream and ref['streamBytes']==95785328,'package reference')
    need(ref['kind']==3074 and ref['name']=='RunInstallNoDir' and ref['key']=='WrappedExe' and ref['sequence']==1604,'action reference')
    expansion=re.sub(r'\[(\w+)\]',lambda m:ref['properties'][m[1]],ref['args'])
    need(expansion==ref['expanded'] and len(expansion.encode())==ref['argsBytes']==251,'expanded args')
    expectedArgs=(expansion.encode()+b'\0').hex()

    need(pin["iso"]==d["iso"]==base["iso"]=="12b61e1050da752d45e7e0b3297f7414a6d7a0bd32098b8b63cab83818ff601e","media")
    need(pin["build"]==d["build"]==base["build"]=="26bb6d201730f5540e1e487af7613f2f","build")
    need(d["proof"]["source_sha256"]==d["proof"]["clone_sha256"]==base["disk"],"clean clone")
    need(v["status"]=="Valid" and v["signer"]==f["signer"] and v["certificate"]==f["certificate"],"publisher")
    need(v["bytes"]==d["bytes"]==95924224,"size")
    need(v["sha512"]==f["line"].split()[0],"SHA512")
    need(v["sha256"]==f["sha256"]==d["sha256"]==d["before"]["msi"]==d["after"]["msi"]=="6dc28633cbd77cb1d044f339185cd467dda39397e4bcca942bfb0ddb2360c681","MSI")
    need(not any(p.lower().startswith('/applications/windows/') or p.lower().endswith('.msi') for p in base["files"]),"clean guest")
    need(sorted(base["files"]+[d["target"]])==d["before"]["files"],"staged")
    need(d["target"]==d["app"]["path"]=="/Users/Owner/Downloads/Firefox Setup 160.0.1.msi","selection")
    for log in res:
        need("ENGINE_OS_KERNEL_ENTRY build="+pin["build"] in log,"boot")
        need(not re.search(r"KERNEL_PANIC|QUARANTIN|(?:code|error|status|errno)\W*(?:0x0*45d|1117)\b|ERROR_IO_DEVICE|\b1117\b|M8_PROCESS_FAULT",log,re.I),"health")
    need("M6_INSTALL_PASS" in res[0] and "M7_DESKTOP_READY build="+pin["build"] in res[1],"guest")
    notice=d["app"]["notice"]
    need(notice=="Cannot install. The x86 helper requests writable executable code. Stage only copies it.","notice")
    need(notice in d["worker"] and 12003 not in d["buttons"] and 12015 in d["buttons"] and 'action=RunInstallNoDir' in d['worker'],"UI")
    need(res[1].count('M8_CPL3_CREATED')==1 and 'M8_JOB_DONE' not in res[1],"no additional installer jobs")
    pos=0
    for s in ["M8_CPL3_CREATED command=0x0000000000000001","Reading the selected original MSI package.",notice,"M8_JOB_FAILED code=0x0000000000000032"]:
        i=res[1].find(s,pos)
        need(i>=pos,"serial order")
        pos=i+len(s)
    need(not d["installed"] and not any(p.lower().startswith('/applications/windows/') for p in d["after"]["files"]),"no product")
    need(d["added"]==sorted(set(d["after"]["files"])-set(d["before"]["files"])) and d["removed"]==sorted(set(d["before"]["files"])-set(d["after"]["files"])),"catalog changes")
    review=d['review']
    stage=d['stage']
    cleanup=d['cleanup']
    need(review['app']==d['app'] and review['buttons']==d['buttons'] and 12016 not in review['buttons'],'review UI')
    need(12016 in stage['buttons'] and 12015 not in stage['buttons'] and 12016 not in cleanup['buttons'],'stage controls')
    need(stage['app']['notice']=='Temporary helper verified. Nothing executed or installed.','stage notice')
    need(cleanup['app']['notice']=='Temporary helper removed.','cleanup notice')
    need('sequence=1604 action=RunInstallNoDir argument-bytes=251' in d['worker'],'review action')
    need('W8_TASK pid=' not in res[1] and 'Mapped PE image:' not in res[1],'unexpected PE execution')
    for item in (review,stage):
        x=item['identity']
        need(x['name']==ref['name'] and x['key']==ref['key'] and x['sequence']==ref['sequence'],'observed action')
        need(x['count']==251 and x['arguments']==expectedArgs,'observed arguments')
        need(x['package']==d['sha256'] and x['payload']==expected_stream and x['root']=='/Applications/Windows/'+guid,'observed package')
    need(review['identity']==stage['identity'],'retained action')
    clean=cleanup['identity']
    need(clean['cleared'] and not any(clean[k] for k in ('root','name','key','sequence','count')) and clean['arguments']=='00'*252 and clean['payload']==clean['package']=='00'*32,'cleanup metadata')
    first=d['before']
    before=review['disk']
    during=stage['disk']
    last=cleanup['disk']
    need(first['files']==before['files'],'staging before click')
    need(first['hashes'].keys()==before['hashes'].keys() and [k for k in first['hashes'] if first['hashes'][k]!=before['hashes'][k]]==['/System/Settings/firstboot11-Owner.bin'],'first boot changes')
    need(before['hashes'][d['target']]==dict(size=95924224,sha256=d['sha256']),'input')
    need(during['files']==sorted(set(before['files'])|{'/Data/Windows',gp,sp,counter,tmp}),'stage paths')
    need(first['generation']<=before['generation']<during['generation']<last['generation'],'volume sequence')
    expected=before['hashes'].copy()
    expected[counter]=dict(size=8,sha256=hashlib.sha256((1).to_bytes(8,'little')).hexdigest(),generation=1)
    expected[tmp]=dict(size=ref['streamBytes'],sha256=ref['stream'],exactPayload=True)
    need(during['hashes']==expected,'payload or counter')
    del expected[tmp]
    need(last['hashes']==expected and last==d['after'],'post-removal files')
    need(set(last['files']) in (set(during['files'])-{tmp},set(during['files'])-{tmp,sp}),'cleanup paths')
    return dict(media=pin,sha256=v["sha256"],outcome=notice,expandedBytes=ref['argsBytes'],verifiedPayloadBytes=ref['streamBytes'],removedHelper=tmp,retained=d['added'],io1117=0)
d=read('firefox/observation.json')
logs=[(w/p).read_text() for p in ['base/install.log','firefox/guest.log']]
print(json.dumps(verify(d,logs),indent=2))
rejected=[]
for label,change in [
    ('tampered installer',lambda a,b:a['after'].update(msi='0'*64)),
    ('incorrect ISO',lambda a,b:a.update(iso='0'*64)),
    ('false success',lambda a,b:b.__setitem__(1,b[1]+'\nM8_JOB_DONE\n')),
    ('hidden product',lambda a,b:a['after']['files'].append('/Applications/Windows/sample/product.bin')),
    ('unexpected install button',lambda a,b:a['buttons'].append(12003)),
    ('wrong selection',lambda a,b:a['app'].update(path='other.msi')),
    ('wrong action',lambda a,b:a['review']['identity'].update(name='Other')),
    ('wrong Binary',lambda a,b:a['stage']['identity'].update(key='Other')),
    ('wrong sequence',lambda a,b:a['stage']['identity'].update(sequence=1)),
    ('improper expansion',lambda a,b:a['review']['identity'].update(arguments='00'*252)),
    ('metadata not cleared',lambda a,b:a['cleanup']['identity'].update(cleared=False)),
    ('payload before permission',lambda a,b:a['review']['disk']['files'].append(tmp)),
    ('payload changed',lambda a,b:a['stage']['disk']['hashes'][tmp].update(sha256='0'*64)),
    ('payload truncated',lambda a,b:a['stage']['disk']['hashes'][tmp].update(size=1)),
    ('payload mismatch',lambda a,b:a['stage']['disk']['hashes'][tmp].update(exactPayload=False)),
    ('counter changed',lambda a,b:a['cleanup']['disk']['hashes'][counter].update(generation=2)),
    ('stale remove',lambda a,b:a['cleanup']['buttons'].append(12016)),
    ('file remains',lambda a,b:a['cleanup']['disk']['files'].append(tmp)),
    ('unexpected PE execution',lambda a,b:b.__setitem__(1,b[1]+'\nW8_TASK pid=1\n')),
    ('IO failure',lambda a,b:b.__setitem__(1,b[1]+'\nERROR_IO_DEVICE 1117\n'))]:
    a=copy.deepcopy(d);b=logs[:];change(a,b)
    try:verify(a,b)
    except ValueError:rejected.append(label);continue
    raise RuntimeError(label)
print('Rejected',len(rejected),'Firefox changes',rejected)





