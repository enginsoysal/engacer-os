from pathlib import Path
import subprocess,sys,json,hashlib
w=Path(__file__).parent
stamp=json.loads((w/'native.json').read_bytes())
r=subprocess.run([sys.executable,'-B',w/'verify.py'],capture_output=True)
if not r.returncode or b'expected guest checksum' not in r.stderr:raise ValueError('original verifier did not reject as expected')
for k in ('anc32','anc64'):
    log=(w/k/'boot1.log').read_text()
    if 'ENGINE_OS_KERNEL_ENTRY build='+stamp['build'] not in log or 'M142_ROOT_EXIT pid=0x0000000000000009 code=0x000000000000006e' not in log:raise ValueError('missing probe rejection')
    if '1117' in log or 'ERROR_IO_DEVICE' in log or 'M8_PROCESS_FAULT' in log:raise ValueError('unexpected error')
    if k=='anc32' and 'api=RemoveDirectoryW result=0x0000000000000000 last=0x0000000000000003' not in log:raise ValueError('missing failed removal')
    print(k,'exit 110, original probe rejected')
