from pathlib import Path
import subprocess,sys,struct,re,hashlib
w=Path(__file__).parent
q=subprocess.run([sys.executable,'-B',w/'verify.py'],capture_output=True,text=True)
if not q.returncode or 'ValueError: logical sizes' not in q.stderr:raise ValueError(q.stderr)
for abi in ['fnt32','fnt64']:
    d=w/abi
    if re.search(r'M8_JOB_FAILED|M8_PROCESS_FAULT|KERNEL_PANIC|QUARANTIN|0x0*45d\b|ERROR_IO_DEVICE|\b1117\b',(d/'boot1.log').read_text()):raise ValueError('health')
    for f in ('report.bin','restart.bin'):
        r=struct.unpack('<112I',(d/f).read_bytes())
        cells=[r[i:i+2] for i in [55,59,67,71,79,83]]
        if not (cells[1]==cells[2] and cells[1][1]>34):raise ValueError('did not reproduce row overlap')
        print(abi,f,'34px pitch cannot isolate cells',cells)
print('Original instrumentation rejection reproduced. No font acceptance based on this run.')

