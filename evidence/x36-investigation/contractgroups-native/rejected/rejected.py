from checks import *
import subprocess,sys
run=subprocess.run([sys.executable,'-B',w/'verify.py'],capture_output=True,text=True)
expect=[(22,'output',[(3,0,100)]),(23,'output',[(1,0,98)]),(24,'output',[(2,0,82)])]
need(run.returncode!=0 and run.stderr.strip().endswith('ValueError: Windows output mismatch '+repr(expect)),run.stderr)
x=read('vri64/observation.json')
raw=bytes.fromhex(x['run']['disk']['hashes'][docs+'report.bin']['hex'])
need(compare(raw)==expect,'not the three captured differences')
for i in range(32):
 test=bytearray(raw)
 test[i*112+12]^=1
 try:delta=compare(test)
 except ValueError:continue
 if i>=27:
    test[i*112+4]^=1
    try:compare(test)
    except ValueError:continue
 else:
    if delta!=expect:continue
 raise ValueError(f'not detected: {i}')
print('Rejected with exactly three secure truncation tail-byte differences. All 32 record controls discriminated.')

