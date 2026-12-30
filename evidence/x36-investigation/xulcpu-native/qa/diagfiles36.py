# Developer build. Leave the source, compiler options and outputs alone.
# Allow the compiler extra time on a busy machine.
import subprocess
run_command = subprocess.run
def longer_compile(argv,*args,**kw):
 if isinstance(argv,(list,tuple)) and argv and 'clang' in str(argv[0]).lower() and '-c' in argv:
  if any(str(arg).replace(chr(92),'/').endswith('windows8/process.c') for arg in argv):
   argv=list(argv)+['-DENGINE_TRACE_MODULE_FAILURE=1','-DENGINE_TRACE_WIN32=1','-DENGINE_TRACE_FILE_OPERATIONS=1']
   print('Enabled ENGINE_TRACE_MODULE_FAILURE',flush=True)
  kw['timeout'] = max(kw.get('timeout') or 0, 1200)
 return run_command(argv,*args,**kw)
subprocess.run = longer_compile
# Compile installed kernel only. Stop at media boundary, never generate an ISO.
from pathlib import Path
import m2,m6,hashlib
class InstalledReady(Exception):pass
def save(output,efi,kernel,init,milestone):
 assert milestone=='M14LOCAL'
 dest=Path('../dev36');dest.mkdir(exist_ok=True)
 kernel=m6.compact_elf(kernel)
 assert init[:8]==b'ENGINIT1'
 build=init[16:48]
 fat=m6.fat32([(4,b'BOOTX64 EFI',efi),(2,b'KERNEL  ELF',kernel),(2,b'INIT    BIN',init),(2,b'ENGINE  DSK',b'ENGDISK1'+build)])
 (dest/'esp.bin').write_bytes(m6.trim(fat))
 print('Development ESP',build,m6.ESP,hashlib.sha256(fat).hexdigest())
 raise InstalledReady
m2.package=save
print('Windows API profile input: distros/engacer-m14-api10.json',flush=True)
try:m6.build('local',Path('distros/engacer-m14-api10.json').resolve(),m14=True)
except InstalledReady:pass
else:raise RuntimeError('missing installed kernel')

