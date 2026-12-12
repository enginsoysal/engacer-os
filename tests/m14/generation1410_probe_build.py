"""Build the native stale file and registry handle probe."""
from pathlib import Path
import sys

ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'tools/build'))
from m1 import command,pinned_tools

def build(out, unchanged_control=False, source=None, extra_flags=(), kernel_exports=(), registry_exports=()):
 out=Path(out);out.mkdir(parents=True,exist_ok=True)
 clang,link=(pinned_tools()[name] for name in ('clang','lld-link'))
 definitions={
  'kernel32':'GetStdHandle GetLastError ReadFile WriteFile CreateFileW CloseHandle ExitProcess GetModuleFileNameW GetCommandLineW CreateProcessW WaitForSingleObject GetExitCodeProcess Sleep',
  'advapi32':'RegCreateKeyExW RegQueryValueExW RegSetValueExW',
 }
 if source is not None:
  definitions['kernel32']+=' GetEnvironmentVariableW'
 definitions['kernel32'] += ''.join(' ' + name for name in kernel_exports)
 definitions['advapi32'] += ''.join(' ' + name for name in registry_exports)
 libraries=[]
 for name,exports in definitions.items():
  definition=out/(name+'.def')
  definition.write_bytes(('LIBRARY '+name+'.dll\nEXPORTS\n'+'\n'.join(exports.split())+'\n').encode())
  library=out/(name+'.lib')
  command([link,'/lib','/machine:x64','/def:'+str(definition),'/out:'+str(library)])
  libraries.append(library)
 source=source or ROOT/'tests/m14/generation1410_probe.c'
 obj=out/'generation-probe.obj'
 flags=['--target=x86_64-pc-windows-msvc','-O2','-Wall','-Wextra','-Werror','-ffreestanding','-fno-builtin','-fno-stack-protector','-mno-stack-arg-probe']
 if unchanged_control:flags.append('-DGENERATION_UNCHANGED_CONTROL')
 command([clang,*flags,*extra_flags,'-I',ROOT/'include','-c',source,'-o',obj])
 image=out/'generation-probe.exe'
 command([link,'/nodefaultlib','/timestamp:0','/subsystem:console','/entry:entry','/dynamicbase','/fixed:no','/out:'+str(image),obj,*libraries])
 return image

if __name__=='__main__':print(build(ROOT/'build/m14-native/stage13/generation-probe'))
