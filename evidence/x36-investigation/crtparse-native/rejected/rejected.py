from checks import *
import subprocess,sys
from fractions import Fraction
run=subprocess.run([sys.executable,'-B',w/'verify.py'],capture_output=True,text=True)
expect=[(792,0x3ff0000000000000,0x3ff0000000000001),(798,0x3ff0000000000000,0x3ff0000000000001),(807,0x3f800000,0x3f800001),(813,0x3f800000,0x3f800001)]
need(run.returncode!=0 and run.stderr.strip().endswith('ValueError: Windows output mismatch '+repr(expect)),run.stderr)
x=read('vri64/observation.json')
raw=bytes.fromhex(x['run']['disk']['hashes'][docs+'report.bin']['hex'])
need(compare(raw)==expect,'not the captured differences')
for i,win,guest in expect:
    text=v[i//12]
    need(text.endswith('1!') and len(text)>900,'long sticky operand')
    step=Fraction(1,2**(52 if i%12 in (0,6) else 23))
    val=Fraction(text[:-1])
    need(Fraction(text[:-2])==1+step/2 and 1+step/2<val<1+step,'exact rational rounding')
for i in range(1200):
 test=bytearray(raw); test[i*8]^=1
 need(compare(test)!=expect,f'not detected: {i}')
print('Strict Windows match rejected at four results. Exact rational arithmetic agrees with the guest. All 1200 record mutations discriminated. No 1117 marker.')

