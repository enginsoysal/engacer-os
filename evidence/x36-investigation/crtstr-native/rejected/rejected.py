from checks import *
import subprocess,sys
run=subprocess.run([sys.executable,'-B',w/'verify.py'],capture_output=True,text=True)
expect=[(553,0,97)]
need(run.returncode!=0 and run.stderr.strip().endswith('ValueError: Windows output mismatch '+repr(expect)),run.stderr)
x=read('vri64/observation.json')
raw=bytes.fromhex(x['run']['disk']['hashes'][docs+'report.bin']['hex'])
need(compare(raw)==expect,'not the captured difference')
need(expected[550:562]==[22,22,0x4141,0,233,969,0xd83d,0xde00,122,0,0x4141,0x4141],'zero-capacity Windows result')
for i in range(670):
 test=bytearray(raw); test[i*4]^=1
 need(compare(test)!=expect,f'not detected: {i}')
print('Strict Windows match rejected at one zero-capacity UTF16 unit. All 670 mutations discriminated. No 1117 marker.')

