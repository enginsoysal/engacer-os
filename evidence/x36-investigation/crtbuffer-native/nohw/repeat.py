from pathlib import Path
import shutil,json,hashlib,subprocess,sys,os
root=Path(__file__).parent.resolve()
r=json.loads((root/'native.json').read_bytes())
asset=root.parent/'crtbufferassets'
pins={**r['files'],'esp.bin':r['esp_trimmed'],'WINDOWS8.ELF':r['runtime']['/System/Windows/runtime8.elf']}
for n in ('msi.dll','msiexec.exe'):pins['msi147/'+n]=r['runtime']['/System/Windows/Installer/'+n]
def src(k):return Path('build/m14-native')/k if k.startswith('msi147/') else asset/k
for k,v in pins.items():assert hashlib.sha256(src(k).read_bytes()).hexdigest()==v,k
print('all matched',flush=True)
target=root.parent/'QA-crtbufferB-36'
target.mkdir()
tasks=[]
for ab in ('','nohw'):
 a=root/ab;w=target/ab
 if ab:w.mkdir()
 for k in ['reference.py','base.py','pin.json','base.json','summarize.py','diagfiles36.py','control.py','prefix.h','fixtures.py','watch.py','pack.py','seed.h','challenge.bin','probe.c','checks.py','verify.py','native.json','README.md']:
    shutil.copyfile(a/k,w/k)
 p=w/'control.py'
 s=p.read_text(encoding='utf-8-sig').replace("dev=Path('../dev36')","dev=Path(__file__).parent/'assets'").replace("b=Path('build/m14-native')","b=dev").replace('if mark in tree and len(stages)<3:',"if mark in tree and len(stages)<3 and tree[mark][1]==4:")
 p.write_text(s)
 shutil.copyfile(root/'repeat.py',w/'repeat.py')
 p=w/'pack.py'
 p.write_text(p.read_text(encoding='utf-8-sig').replace("'verify.py','checks.py'","'verify.py','checks.py','repeat.py'"))
 for k,v in pins.items():
    p=w/'assets'/k
    p.parent.mkdir(parents=True,exist_ok=True)
    shutil.copyfile(src(k),p)
    assert hashlib.sha256(p.read_bytes()).hexdigest()==v
 (w/'vri64').mkdir()
 shutil.copytree(a/'vri64/inputs',w/'vri64/inputs')
 for f in (a/'vri64').iterdir():
    if f.suffix in ('.json','.txt','.log'):shutil.copyfile(f,w/'vri64'/f.name)
 with open(w/'vri64.log','w') as f:
    env=os.environ.copy();env['QA36_MAP']=str(w/'assets/kernel.map')
    tasks.append(subprocess.Popen([sys.executable,'-u','-B',w/'control.py',w/'vri64/inputs',os.environ['ENGACER_QA_BASE'],'vri64'],env=env,stdout=f,stderr=subprocess.STDOUT))
for t in tasks:print(t.wait(),flush=True)

