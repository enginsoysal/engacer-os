from fixtures import *
import re
out=w/'reader.exe'
seed=w/'challenge.json'
if not seed.exists():
    seed.write_text(json.dumps([0xd800+secrets.randbelow(1024),0xdc00+secrets.randbelow(1024)])+'\n')
hi,lo=json.loads(seed.read_bytes())
names='GetLastError SetLastError WideCharToMultiByte ExitProcess CloseHandle CreateFileW WriteFile'.split()
with tempfile.TemporaryDirectory() as t:
    d=Path(t)
    (d/'k.def').write_text('LIBRARY kernel32.dll\nEXPORTS\n'+'\n'.join(names)+'\n')
    run('lld-link','/lib','/machine:x64','/def:'+str(d/'k.def'),'/out:'+str(d/'k.lib'))
    run('clang','--target=x86_64-pc-windows-msvc','-O1','-ffreestanding','-fno-builtin','-fno-stack-protector','-Wall','-Werror','-DHI='+str(hi),'-DLO='+str(lo),'-c',w/'measure.c','-o',d/'measure.obj')
    run('lld-link','/nodefaultlib','/timestamp:0','/subsystem:console','/manifest:no','/entry:entry','/dynamicbase','/fixed:no','/out:'+str(out),d/'measure.obj',d/'k.lib')
imports=subprocess.check_output(['llvm-readobj','--coff-imports',out],text=True)
assert 'Name: kernel32.dll' in imports and sorted(re.findall(r'Symbol: (\w+)',imports))==sorted(names),imports
print(sha(out.read_bytes()),hi,lo)
if (w/'fixtures.json').exists():
    assert sha(out.read_bytes())==json.loads((w/'fixtures.json').read_bytes())['reader']['files']['reader.exe']
