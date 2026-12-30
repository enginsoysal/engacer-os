from pathlib import Path
import json,re,hashlib,shutil,sys,subprocess
w=Path(__file__).parent
d=w/'public'
d.mkdir(exist_ok=True)
src=w.parent/'MSI-k32pe'/'first'
for n in ('peoracle.py','kernel32-mapped.json','ntdll-mapped.json','nss.py','nss.json','layout.py','layout.json','archive.py','imports.py','table.py','registered.json','imports.json','reference.json','rollback.py','base.py','pin.json','original.json','verify.py','README.md','pack.py'):
 shutil.copyfile(w/n,d/n)
for n in ('observation.json','products.png','guest.log'):
 shutil.copyfile(w/'result'/n,d/n)
data=json.loads((src/'observation.json').read_bytes())
(d/'before.json').write_text(json.dumps(data['before'],indent=2))
(d/'worker.log').write_text(data['runtime_output'])
raw=(src/'guest.log').read_bytes()
(d/'setup-serial.sha256').write_text(hashlib.sha256(raw).hexdigest()+'\n')
log=raw.decode()
assert not re.search(r'M8_PROCESS_FAULT|KERNEL_PANIC|QUARANTIN|0x0*45d\b|ERROR_IO_DEVICE|\b1117\b',log,re.I)
(d/'setup-events.log').write_text(''.join(line for line in log.splitlines(True) if re.match('PE32_BIND_ERROR|M142_CHILD_EXIT|W8_PROCESS_CREATE|M8_JOB_FAILED|M142_ROOT_EXIT|M7_DESKTOP_READY',line)))
assert not any(f.suffix.lower() in ('.msi','.dll','.exe','.elf') or re.search(rb'4d5a9000'+rb'03000000|'+Path.home().name.encode()+rb'|[0-9A-Fa-f]{200}',f.read_bytes(),re.I) for f in d.iterdir())
subprocess.run([sys.executable,'-B',d/'verify.py'],check=True)
paths=sorted(f for f in d.iterdir() if f.name!='SHA256SUMS')
(d/'SHA256SUMS').write_text(''.join(f'{hashlib.sha256(f.read_bytes()).hexdigest()}  {f.name}\n' for f in paths))
print(len(paths),hashlib.sha256((d/'SHA256SUMS').read_bytes()).hexdigest())



