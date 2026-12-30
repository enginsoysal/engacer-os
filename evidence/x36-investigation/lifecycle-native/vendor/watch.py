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
source='47d9e40f97d333a305381d20f0c96b082cf7cdfe'
status=subprocess.check_output(['git','diff','--name-only',source],text=True).splitlines()+subprocess.check_output(['git','ls-files','--others','--exclude-standard'],text=True).splitlines()
print('changed from source',status)
assert all(f.startswith('tests/') or f.startswith('docs/') or f.startswith('evidence/') for f in status)
runtime={v:sha(assets/rel) for v,rel in [('/System/Windows/runtime8.elf','WINDOWS8.ELF'),('/System/Windows/Installer/msi.dll','msi147/msi.dll'),('/System/Windows/Installer/msiexec.exe','msi147/msiexec.exe')]}
datum=dict(source=source,auxiliary_diff=status,build=(assets/'INIT.BIN').read_bytes()[16:48].decode(),runtime=runtime,files={n:sha(assets/n) for n in ['BOOTX64.EFI','INIT.BIN','KERNEL.ELF','kernel.map']},esp_trimmed=sha(repo.parent/'dev36/esp.bin'),build_confirmation=build.read_text().splitlines()[-1])
profile='distros/engacer-m14-api10.json'
assert 'Windows API profile input: '+profile in build.read_text().splitlines()
assert 'Enabled ENGINE_TRACE_MODULE_FAILURE' in build.read_text().splitlines()
datum['builder_sha256']=sha(w/'diagmodule36.py')
datum['profile']=profile
datum['profile_sha256']=sha(repo/profile)
print(datum)
assert datum['build'] in datum['build_confirmation']
(w/'native.json').write_text(json.dumps(datum,indent=2))
from exports_check import preflight
preflight(assets)
scripts={}
for k in ['dupfirefox','dupthunderbird']:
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





