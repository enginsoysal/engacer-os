from checks import *
import subprocess,sys
run=subprocess.run([sys.executable,'-B',w/'verify.py'],capture_output=True,text=True)
expect=[(168,0xfff8000000000000,0x7ff8000000000000),(170,0xffc00000,0x7fc00000),(203,0,34),(207,0,34),(211,0,34),(219,0,34)]
need(run.returncode!=0 and run.stderr.strip().endswith('ValueError: Windows output mismatch '+repr(expect)),run.stderr)
x=read('vri64/observation.json')
raw=bytes.fromhex(x['run']['disk']['hashes'][docs+'report.bin']['hex'])
need(compare(raw)==expect,'not the captured differences')
for i in range(300):
 test=bytearray(raw); test[i*8]^=1
 need(compare(test)!=expect,f'not detected: {i}')
print('Rejected with two NaN sign and four powf errno differences. All 300 record mutations discriminated. No 1117 marker.')

