from pathlib import Path
import time,subprocess,sys,json,hashlib
w=Path(__file__).parent
repo=Path.cwd()
assets=repo/'build/m14-native'
build=repo.parent/'controls36build.log'
def sha(f):return hashlib.sha256(f.read_bytes()).hexdigest()
wait=time.monotonic()+3600
while 'Development ESP' not in build.read_text():
 if 'Traceback' in build.read_text() or time.monotonic()>wait:raise ValueError(build.read_text()[-500:])
 time.sleep(5)
source='95f916a600d94415de37db2e0e3d6ef00c705c8a'
status=subprocess.check_output(['git','diff','--name-only',source],text=True).splitlines()+subprocess.check_output(['git','ls-files','--others','--exclude-standard'],text=True).splitlines()
print('changed from source',status)
assert all(f.startswith('tests/') or f.startswith('docs/') or f.startswith('evidence/') for f in status)
runtime={v:sha(assets/rel) for v,rel in [('/System/Windows/runtime8.elf','WINDOWS8.ELF'),('/System/Windows/Installer/msi.dll','msi147/msi.dll'),('/System/Windows/Installer/msiexec.exe','msi147/msiexec.exe')]}
assert "Windows API profile input: distros/engacer-m14-api10.json" in build.read_text()
datum=dict(profile="distros/engacer-m14-api10.json",source=source,auxiliary_diff=status,build=(assets/'INIT.BIN').read_bytes()[16:48].decode(),runtime=runtime,files={n:sha(assets/n) for n in ['BOOTX64.EFI','INIT.BIN','KERNEL.ELF','kernel.map']},esp_trimmed=sha(repo.parent/'dev36/esp.bin'),build_confirmation=build.read_text().splitlines()[-1])
assert 'Enabled ENGINE_TRACE_MODULE_FAILURE' in build.read_text()
print(datum)
assert datum['build'] in datum['build_confirmation']
(w/'native.json').write_text(json.dumps(datum,indent=2))
assert '-DENGINE_TRACE_FILE_OPERATIONS=1' in (w/'diagfiles36.py').read_text()
import shutil
r=w.parent/'QA-isofireI-36'
b=r/'assets'
b.mkdir()
(b/'msi147').mkdir()
for name in ['kernel.map','WINDOWS8.ELF','msi147/msiexec.exe','msi147/msi.dll']:shutil.copyfile(assets/name,b/name)
shutil.copyfile(repo.parent/'dev36/esp.bin',b/'esp.bin')
shutil.copyfile(w/'native.json',r/'native.json')
subprocess.run([sys.executable,'-B',w/'peoracle.py',assets/'system36/ntdll.dll',assets/'WINDOWS8.ELF'],check=True)
subprocess.run([sys.executable,'-B',w/'peoracle.py',assets/'system36/kernel32.dll',assets/'WINDOWS8.ELF'],check=True)
scripts={}
for k in ['vri64']:
 scripts[k]=['control.py',w/k/'inputs',Path(__import__('os').environ['ENGACER_QA_BASE']),k]
scripts['isolated']=[r/'control.py',r/'vri64/inputs',r,'vri64']
query=w.parent/'QA-queryself-36'
shutil.copyfile(w/'native.json',query/'native.json')
scripts['self']=[query/'control.py',query/'vri64/inputs',Path(__import__('os').environ['ENGACER_QA_BASE']),'vri64']
running=[]
for key,args in scripts.items():
 print('starting',key,flush=True)
 with open(w/(key+'.log'),'w') as f:
    running.append((key,subprocess.Popen([sys.executable,'-u','-B',w/args[0],*args[1:]],stdout=f,stderr=subprocess.STDOUT)))
 time.sleep(7)
for key,p in running:
 result=p.wait(); print(key,result,flush=True)
 if result:raise RuntimeError('failed '+key)







