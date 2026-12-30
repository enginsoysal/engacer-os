from checks import *
import subprocess,sys
run=subprocess.run([sys.executable,'-B',w/'verify.py'],capture_output=True,text=True)
expect=[(offset+i,c,175) for offset,text in [(672,b'fffffff'),(789,b'8463847412'),(867,b'f')] for i,c in enumerate(text)]
need(run.returncode!=0 and run.stderr.strip().endswith('ValueError: Windows output mismatch '+repr(expect)),run.stderr)
x=read('vri64/observation.json')
raw=bytes.fromhex(x['run']['disk']['hashes'][docs+'report.bin']['hex'])
need(compare(raw)==expect,'not the captured difference')
for i in range(1136):
 test=bytearray(raw); test[i*8]^=1
 need(compare(test)!=expect,f'not detected: {i}')
print('Strict Windows match rejected at 18 residual _ltoa_s bytes. All 1136 mutations discriminated. No 1117 marker.')

