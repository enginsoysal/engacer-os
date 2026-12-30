from checks import *
import subprocess,sys
run=subprocess.run([sys.executable,'-B',w/'verify.py'],capture_output=True,text=True)
expect=[(1059,937,16705),(1060,55357,16705),(1061,56898,16705),(1062,122,16705)]
need(run.returncode!=0 and run.stderr.strip().endswith('ValueError: Windows output mismatch '+repr(expect)),run.stderr)
x=read('vri64/observation.json')
raw=bytes.fromhex(x['run']['disk']['hashes'][docs+'report.bin']['hex'])
need(compare(raw)==expect,'not the captured differences')
for i in [*range(1132),*range(1134,1280)]:
 test=bytearray(raw); test[i*4]^=1
 try:delta=compare(test)
 except ValueError:continue
 need(delta!=expect,f'not detected: {i}')
print('Rejected with exactly four secure truncation UTF16 tail differences. All 1278 deterministic record controls discriminated.')
print('Default locale vs explicit C: ',sum(a!=b for a,b in zip(refs['values'],read('host-default.json')['values'])))
