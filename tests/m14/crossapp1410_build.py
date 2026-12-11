"""Build the native cross-AppId access probe."""
from pathlib import Path
import sys

ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'tools/build'))
from m1 import command,pinned_tools

def build(shared=None):
 out=ROOT/'build/m14-native/stage13x/crossapp1410-fixtures'
 out.mkdir(parents=True,exist_ok=True)
 clang,link=(pinned_tools()[name] for name in ('clang','lld-link'))
 flags=['--target=x86_64-pc-windows-msvc','-O2','-Wall','-Wextra','-Werror',
        '-ffreestanding','-fno-builtin','-fno-stack-protector','-mno-stack-arg-probe']
 for library,symbols in {
  'kernel32':'LoadLibraryW GetProcAddress GetLastError GetTempPathW CreateFileW ReadFile WriteFile GetStdHandle CloseHandle ExitProcess',
  'advapi32':'RegCreateKeyExW RegQueryValueExW RegSetValueExW RegCloseKey',
 }.items():
  definition=out/(library+'.def')
  definition.write_bytes(('LIBRARY '+library+'.dll\nEXPORTS\n'+'\n'.join(symbols.split())+'\n').encode())
  command([link,'/lib','/machine:x64','/def:'+str(definition),'/out:'+str(out/(library+'.lib'))])
 source=Path(__file__).resolve().parent/'crossapp1410_native.c'
 text=source.read_text(encoding='utf-8')
 variants={
  'dll':('\\\\Applications\\\\Windows\\\\{A23B657D-838B-4C9B-8F9D-386E50C1A76B}\\\\System\\\\System32\\\\bundle-test.dll','\\\\Users\\\\Owner\\\\Documents\\\\shared-dll.bin'),
  'temp':('\\\\Applications\\\\Windows\\\\{A23B657D-838B-4C9B-8F9D-386E50C1A76B}\\\\.Engacer\\\\Temp\\\\0c137590566279cf9aa0d442a1c7fd09\\\\bundle-test.bin','\\\\Users\\\\Owner\\\\Documents\\\\shared-temp.bin'),
  'registry':('\\\\Applications\\\\Windows\\\\{A23B657D-838B-4C9B-8F9D-386E50C1A76B}\\\\.Engacer\\\\Registry\\\\0c137590566279cf9aa0d442a1c7fd09\\\\kc458a0a3b1d88fc6f0952af1e0105944.ed5b8120601641c516d02ed9dc643','\\\\Users\\\\Owner\\\\Documents\\\\shared-registry.bin'),
 }
 if shared:
  old,new=variants[shared]
  assert old in text
  text=text.replace(old,new)
 variant='baseline' if shared is None else 'shared-'+shared
 source_file=out/(variant+'.c');source_file.write_text(text,encoding='utf-8')
 object_file=out/(variant+'.obj')
 command([clang,*flags,'-c',source_file,'-o',object_file])
 image=out/(variant+'.exe')
 command([link,'/nodefaultlib','/timestamp:0','/subsystem:console','/entry:entry',
          '/dynamicbase','/fixed:no','/out:'+str(image),object_file,
          out/'kernel32.lib',out/'advapi32.lib'])
 return image

if __name__=='__main__':print(build())
