from checks import *
import subprocess,sys
run=subprocess.run([sys.executable,'-B',w/'verify.py'],capture_output=True,text=True)
expect=[(594,175,49)]
need(run.returncode!=0 and run.stderr.strip().endswith('ValueError: Windows output mismatch '+repr(expect)),run.stderr)
x=read('vri64/observation.json')
raw=bytes.fromhex(x['run']['disk']['hashes'][docs+'report.bin']['hex'])
need(compare(raw)==expect,'not the captured difference')
for i in range(1136):
 test=bytearray(raw); test[i*8]^=1
 need(compare(test)!=expect,f'not detected: {i}')
print('Strict Windows match rejected at one residual _ltoa_s byte. All 1136 mutations discriminated. No 1117 marker.')

