from checks import *
import subprocess,sys
run=subprocess.run([sys.executable,'-B',w/'verify.py'],capture_output=True,text=True)
expect=[(528,0xfff8000000000000,0x405f100000000000),(536,0xfff0000000000000,0x405f500000000000)]
need(run.returncode!=0 and run.stderr.strip().endswith('ValueError: Windows output mismatch '+repr(expect)),run.stderr)
x=read('vri64/observation.json')
raw=bytes.fromhex(x['run']['disk']['hashes'][docs+'report.bin']['hex'])
need(compare(raw)==expect,'not the captured difference')
for i in range(554):
 test=bytearray(raw); test[i*8]^=4
 need(compare(test)!=expect,f'not detected: {i}')
print('Strict Windows match rejected at two log10 callback results. All 554 mutations discriminated. No 1117 marker.')

