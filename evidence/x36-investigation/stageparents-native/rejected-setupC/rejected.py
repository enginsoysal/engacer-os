from pathlib import Path
import subprocess,sys,json,hashlib
w=Path(__file__).parent
stamp=json.loads((w/'native.json').read_bytes())
r=subprocess.run([sys.executable,'-B',w/'verify.py'],capture_output=True)
if not r.returncode or b'private bytes' not in r.stderr:raise ValueError('original verifier did not reject as expected')
for k in ('anc32','anc64'):
    log=(w/k/'boot1.log').read_text()
    if 'ENGINE_OS_KERNEL_ENTRY build='+stamp['build'] not in log or 'M142_ROOT_EXIT pid=0x0000000000000009 code=0x00000000388832b2' not in log:raise ValueError('missing probe return')
    if '1117' in log or 'ERROR_IO_DEVICE' in log or 'M8_PROCESS_FAULT' in log:raise ValueError('unexpected error')
    x=json.loads((w/k/'observation.json').read_bytes())
    samples=x['staged-samples']
    slots=[v for sample in samples for f,v in sample['hashes'].items() if f.endswith('/proof.bin')]
    if len(slots)!=1 or slots[0]['size']!=0 or slots[0]['sha256']!=hashlib.sha256(b'').hexdigest():raise ValueError('expected empty creation sample')
    print(k,'only empty creation sample captured, rejected despite exact guest return')
