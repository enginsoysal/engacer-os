from pathlib import Path
import tempfile,hashlib,subprocess,re,sys,json
if not __debug__:raise RuntimeError('No -O')
w=Path(__file__).parent
exe='C:/Program Files/7-Zip/7z.exe'
sha=lambda b:hashlib.sha256(b).hexdigest()
refs=json.loads((w/'reference.json').read_bytes())
for name in ('firefox','thunderbird'):
 src=Path(sys.argv[1])/(name+'.msi')
 ref=refs['seal'+name]
 assert sha(src.read_bytes())==ref['msi']
 folder=w/('geo'+name)
 folder.mkdir(exist_ok=True)
 with tempfile.TemporaryDirectory() as d:
  helper=Path(d)/'archive.7z'
  stream=subprocess.check_output([exe,'x','-so',src,'Binary.WrappedExe'])
  assert sha(stream)==ref['stream']
  ix=stream.index(bytes.fromhex('377abcaf271c'))
  helper.write_bytes(stream[ix:])
  del stream
  child=subprocess.check_output([exe,'x','-so',helper,'setup.exe'])
  assert child[:2]==b'MZ'
  (folder/'setup.exe').write_bytes(child)
  data=dict(msi=ref['msi'],wrapped=ref['stream'],offset=ix,setup=sha(child),size=len(child))
  print(name,data)
  headers=subprocess.check_output(['llvm-readobj','--coff-imports','--file-headers','setup.exe'],cwd=folder,text=True)
  assert 'IMAGE_FILE_MACHINE_I386' in headers
  for s in ('RegEnumKeyW','RegEnumValueW','RegDeleteKeyW','RegDeleteValueW'):assert 'Symbol: '+s in headers
  (folder/'imports.log').write_text(headers)
  (folder/'supply.json').write_text(json.dumps(data,indent=2))

