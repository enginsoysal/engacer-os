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
 time.sleep(20)
source='ee352e8ae50a59dafee89594021df8552d4d5f3c'
status=subprocess.check_output(['git','diff','--name-only',source],text=True).splitlines()+subprocess.check_output(['git','ls-files','--others','--exclude-standard'],text=True).splitlines()
print('changed from source',status)
assert all(f.startswith('tests/') or f.startswith('docs/') or f.startswith('evidence/') for f in status)
runtime={v:sha(assets/rel) for v,rel in [('/System/Windows/runtime8.elf','WINDOWS8.ELF'),('/System/Windows/Installer/msi.dll','msi147/msi.dll'),('/System/Windows/Installer/msiexec.exe','msi147/msiexec.exe')]}
assert "Windows API profile input: distros/engacer-m14-api10.json" in build.read_text()
datum=dict(profile="distros/engacer-m14-api10.json",source=source,auxiliary_diff=status,build=(assets/'INIT.BIN').read_bytes()[16:48].decode(),runtime=runtime,files={n:sha(assets/n) for n in ['BOOTX64.EFI','INIT.BIN','KERNEL.ELF','kernel.map']},esp_trimmed=sha(repo.parent/'dev36/esp.bin'),build_confirmation=build.read_text().splitlines()[-1])
assert datum['esp_trimmed']=='ad034f5768e7e921a6722710b86e7f06e50c14b154c09e0c13ef73e480cb2110'
print(datum)
assert datum['build'] in datum['build_confirmation']
(w/'native.json').write_text(json.dumps(datum,indent=2))
from exports_check import preflight
preflight(assets)
scripts={}
for k in ['xfr32']:
 scripts[k]=['control.py',w/k/'inputs',Path(__import__('os').environ['ENGACER_QA_BASE']),k]
running=[]
for key,args in scripts.items():
 print('starting',key,flush=True)
 with open(w/(key+'.log'),'w') as f:
    running.append((key,subprocess.Popen([sys.executable,'-u','-B',w/args[0],*args[1:]],stdout=f,stderr=subprocess.STDOUT)))
 time.sleep(7)
for key,p in running:
 result=p.wait(); print(key,result,flush=True)
 if result:raise RuntimeError('failed '+key)





