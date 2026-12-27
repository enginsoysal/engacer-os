"""X36 diagnostic candidate. This verifies a measured blocker, not application compatibility."""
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
def verify(d,res):
    need(pin["iso"]==d["iso"]==base["iso"]=="62107a747bc7752a832fb63968c07e334ba92c0b0192bcd62071f89ac99cee69","media")
    need(pin["build"]==d["build"]==base["build"],"build")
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
    need(notice in d["worker"] and 12003 not in d["buttons"],"UI")
    need(res[1].count('M8_CPL3_CREATED')==1 and 'M8_JOB_DONE' not in res[1],"no additional installer jobs")
    pos=0
    for s in ["M8_CPL3_CREATED command=0x0000000000000001","Reading the selected original MSI package.",notice,"M8_JOB_FAILED code=0x0000000000000032"]:
        i=res[1].find(s,pos)
        need(i>=pos,"serial order")
        pos=i+len(s)
    need(not d["installed"] and not any(p.lower().startswith('/applications/windows/') for p in d["after"]["files"]),"no product")
    need(d["added"]==sorted(set(d["after"]["files"])-set(d["before"]["files"])) and d["removed"]==sorted(set(d["before"]["files"])-set(d["after"]["files"])),"catalog changes")
    need(d['before']['files']==d['after']['files'] and not d['added'] and not d['removed'],'paths')
    contents=read('trial/compare.json')
    changes=sorted(p for p,h in contents['original'].items() if h!=contents['after'][p])
    need(changes==contents['changed']==['/System/Settings/firstboot11-Owner.bin'],'file changes')
    need(set(contents['original'])|{d['target']}==set(contents['after']) and contents['after'][d['target']]==d['sha256'],'input on disk')
    return dict(media=pin,sha256=v["sha256"],outcome=notice,added=d["added"],removed=d["removed"],io1117=0)
d=read('trial/observation.json')
logs=[(w/p).read_text() for p in ['base/install.log','trial/guest.log']]
print(json.dumps(verify(d,logs),indent=2))
rejected=[]
for label,change in [
    ('tampered installer',lambda a,b:a['after'].update(msi='0'*64)),
    ('incorrect ISO',lambda a,b:a.update(iso='0'*64)),
    ('false success',lambda a,b:b.__setitem__(1,b[1]+'\nM8_JOB_DONE\n')),
    ('hidden product',lambda a,b:a['after']['files'].append('/Applications/Windows/sample/product.bin')),
    ('unexpected install button',lambda a,b:a['buttons'].append(12003)),
    ('wrong selection',lambda a,b:a['app'].update(path='other.msi')),
    ('IO failure',lambda a,b:b.__setitem__(1,b[1]+'\nERROR_IO_DEVICE 1117\n'))]:
    a=copy.deepcopy(d);b=logs[:];change(a,b)
    try:verify(a,b)
    except ValueError:rejected.append(label);continue
    raise RuntimeError(label)
def check_sections(pe,llvm):
    need(pe['msi']==v['sha256'] and pe['action']=='RunInstallNoDir' and pe['kind']==3074 and pe['source']=='WrappedExe','MSI relation')
    need(pe['sha256']=='a33f62ee551ff8308edee0eb4078a14e3190d6da230c735317b1f390662c1816','stream hash')
    need((pe['machine'],pe['magic'],pe['length'],pe['imageBytes'])==(332,267,95785328,286720),'PE header')
    sections=pe['sections']
    need([(s['name'],s['flags']) for s in sections]==[('UPX0',0xe0000080),('UPX1',0xe0000040),('.rsrc',0xc0000040)],'section flags')
    flagged=[]
    for s in sections:
        part=llvm.split('Name: '+s['name']+' ')[1].split('  }')[0]
        flags=s['flags']
        need(('(0x%X)'%flags) in part and ('IMAGE_SCN_MEM_WRITE' in part)==bool(flags&0x80000000) and ('IMAGE_SCN_MEM_EXECUTE' in part)==bool(flags&0x20000000),'LLVM section')
        if flags&0xa0000000==0xa0000000:flagged.append(s['name'])
    first=sections[0]
    need(0<max(first['size'],first['rawSize'])<=pe['imageBytes']-first['rva'],'section extent')
    need((first['rva']&4095)==0 and first['rva']>=((pe['headers']+4095)&~4095),'alignment')
    r=pe['parser']
    need(r['accepted']==0 and r['length']==pe['length'] and r['imageBytes']==pe['imageBytes'] and r['firstFlags']==first['flags'] and r['lastRead']==pe['firstSection']==488 and r['lastSize']==40 and r['reads']==4,'header rejection')
    need(pe['candidateHeader']=='d81b07fc352a3afc5b2402da62ab84c9058e902f8022c550ce42dfe0c489dafb','header source')
    return flagged
pe=read('pe.json')
llvm=(w/'sections.txt').read_text()
print('Sections with both flags',check_sections(pe,llvm))
for label,change in [
    ('other action',lambda a:a.update(kind=2)),
    ('substitute helper',lambda a:a.update(sha256='0'*64)),
    ('hide write',lambda a:a['sections'][0].update(flags=0x60000080)),
    ('incorrect extent',lambda a:a['sections'][0].update(size=a['imageBytes'])),
    ('parser acceptance',lambda a:a['parser'].update(accepted=1))]:
    a=copy.deepcopy(pe);change(a)
    try:check_sections(a,llvm)
    except ValueError:rejected.append(label);continue
    raise RuntimeError(label)

print('Rejected',len(rejected),'changes',rejected)



