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
source='c74906ff9344afe00db3b33eabd736270d0e0fcb'
status=subprocess.check_output(['git','diff','--name-only',source],text=True).splitlines()+subprocess.check_output(['git','ls-files','--others','--exclude-standard'],text=True).splitlines()
print('changed from source',status)
temp='distros/engacer-x36-package-qa.json'
profile=json.loads((repo/temp).read_text(encoding='utf-8-sig'))
assert profile.pop('msix_publishers')==['7b5527d3f97263bf9ce2099666e69feaee3d17aecafe9b91a0e95fcb8c0e37c0']
assert profile==json.loads((repo/'distros/engacer-m14-api10.json').read_text(encoding='utf-8-sig'))
assert all(f==temp or f.startswith('tests/') or f.startswith('docs/') or f.startswith('evidence/') for f in status)
runtime={v:sha(assets/rel) for v,rel in [('/System/Windows/runtime8.elf','WINDOWS8.ELF'),('/System/Windows/Installer/msi.dll','msi147/msi.dll'),('/System/Windows/Installer/msiexec.exe','msi147/msiexec.exe')]}
assert "Windows API profile input: distros/engacer-x36-package-qa.json" in build.read_text()
datum=dict(pin='7b5527d3f97263bf9ce2099666e69feaee3d17aecafe9b91a0e95fcb8c0e37c0',test_profile_sha256=sha(repo/temp),profile="distros/engacer-x36-package-qa.json",source=source,auxiliary_diff=status,build=(assets/'INIT.BIN').read_bytes()[16:48].decode(),runtime=runtime,files={n:sha(assets/n) for n in ['BOOTX64.EFI','INIT.BIN','KERNEL.ELF','kernel.map']},esp_trimmed=sha(repo.parent/'dev36/esp.bin'),build_confirmation=build.read_text().splitlines()[-1])
assert 'Enabled ENGINE_TRACE_MODULE_FAILURE' in build.read_text()
print(datum)
assert datum['build'] in datum['build_confirmation']
(w/'native.json').write_text(json.dumps(datum,indent=2))
assert '-DENGINE_TRACE_FILE_OPERATIONS=1' in (w/'diagfiles36.py').read_text()
scripts={}
for k in ['vri64']:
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






