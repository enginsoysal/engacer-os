from pathlib import Path
import subprocess,sys,struct,re,hashlib
w=Path(__file__).parent
q=subprocess.run([sys.executable,'-B',w/'verify.py'],capture_output=True,text=True)
if not q.returncode or 'field expected actual' not in q.stderr:raise ValueError(q.stderr)
for abi in ['spc32','spc64']:
    d=w/abi
    if re.search(r'M8_JOB_FAILED|M8_PROCESS_FAULT|KERNEL_PANIC|QUARANTIN|0x0*45d\b|ERROR_IO_DEVICE|\b1117\b',(d/'boot1.log').read_text()):raise ValueError('health')
    for f in ('report.bin','restart.bin'):
        r=struct.unpack('<128I',(d/f).read_bytes())
        payload=(r[7]+4095)//4096
        if not (r[27]-r[59]==payload+1 and r[27]==r[91]):raise ValueError('did not reproduce gap')
        print(abi,f,'payload blocks',payload,'observed use',r[27]-r[59],'restored',r[91])
print('Rejected payload-only accounting. This does not identify the extra allocation by itself.')

