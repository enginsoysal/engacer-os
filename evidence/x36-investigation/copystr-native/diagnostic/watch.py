from pathlib import Path
import time,subprocess,sys,json,hashlib
w=Path(__file__).parent
repo=Path.cwd()
assets=repo/'build/m14-native'
build=repo.parent/'decor36build.log'
def sha(f):return hashlib.sha256(f.read_bytes()).hexdigest()
wait=time.monotonic()+4200
while 'Development ESP' not in build.read_text():
 if 'Traceback' in build.read_text() or time.monotonic()>wait:raise ValueError(build.read_text()[-500:])
 time.sleep(20)
source='67d3f2aab96de8e6cceaf3ef836981088fa549ef'
status=subprocess.check_output(['git','diff','--name-only',source],text=True).splitlines()+subprocess.check_output(['git','ls-files','--others','--exclude-standard'],text=True).splitlines()
print('changed from source',status)
assert all(f.startswith(('tests/','docs/','evidence/')) for f in status)
runtime={v:sha(assets/rel) for v,rel in [('/System/Windows/runtime8.elf','WINDOWS8.ELF'),('/System/Windows/Installer/msi.dll','msi147/msi.dll'),('/System/Windows/Installer/msiexec.exe','msi147/msiexec.exe')]}
datum=dict(source=source,auxiliary_diff=status,build=(assets/'INIT.BIN').read_bytes()[16:48].decode(),runtime=runtime,files={n:sha(assets/n) for n in ['BOOTX64.EFI','INIT.BIN','KERNEL.ELF','kernel.map']},esp_trimmed=sha(repo.parent/'dev36/esp.bin'),build_confirmation=build.read_text().splitlines()[-1])
print(datum)
prior=json.loads((w/'prior.json').read_bytes())
assert prior['source']=='88d023421fa797bde75995c38df6ec7969b9f89d' and prior['source']!=datum['source'] and prior['runtime']==datum['runtime']
assert datum['build'] in datum['build_confirmation']
(w/'native.json').write_text(json.dumps(datum,indent=2))
scripts={}
for short in ['firefox','thunderbird']:
 key='dcr'+short
 scripts[key]=['trial.py','../../x15/'+short+'.msi',json.loads((w/'reference.json').read_bytes())['seal'+short]['msi'],key,'../../x367/qa/base']
running=[]
for key,args in scripts.items():
 print('starting',key,flush=True)
 with open(w/(key+'.log'),'w') as f:
    running.append((key,subprocess.Popen([sys.executable,'-u','-B',w/args[0],*args[1:]],stdout=f,stderr=subprocess.STDOUT)))
 time.sleep(7)
for key,p in running:
 print(key,p.wait(),flush=True)









































