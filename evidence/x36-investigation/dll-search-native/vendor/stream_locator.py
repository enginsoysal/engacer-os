"""Independent payload offsets from the original MSI pair. Usage: python stream_locator.py INPUT_DIR"""
from pathlib import Path
import subprocess,hashlib,json,sys
if not __debug__:raise RuntimeError('no -O')
w=Path(__file__).parent
refs=json.loads((w/'reference.json').read_bytes())
for name in ['firefox','thunderbird']:
 msi=Path(sys.argv[1])/(name+'.msi')
 ref=refs['seal'+name]
 assert hashlib.sha256(msi.read_bytes()).hexdigest()==ref['msi']
 s=subprocess.check_output(['C:/Program Files/7-Zip/7z.exe','x','-so',msi,'Binary.WrappedExe'])
 assert hashlib.sha256(s).hexdigest()==ref['stream']
 offset=s.index(bytes.fromhex('377abcaf271c'))
 print(name,len(s),offset)

