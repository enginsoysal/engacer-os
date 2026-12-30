from checks import *
import subprocess,sys
run=subprocess.run([sys.executable,'-B',w/'verify.py'],capture_output=True,text=True)
x=read('vri64/observation.json')
raw=bytes.fromhex(x['run']['disk']['hashes'][docs+'report.bin']['hex'])
nosnap=read('nosnap.json')
changed=[i for i,(a,b) in enumerate(zip(refs,nosnap)) if a!=b]
need(changed==[v for i in range(6,28,4) for v in (i,i+1)],'snapshot rows')
expect=[(i,len(refs[i]),len(nosnap[i])) for i in changed]+[(64+i,refs[i],nosnap[i]) for i in changed]
need(compare(raw)==expect,'not the captured differences')
need(run.returncode!=0 and run.stderr.strip().endswith('ValueError: Windows output mismatch '+repr(expect)),run.stderr)
for i in range(92):
 test=bytearray(raw); test[i*4 if i<64 else 256+384*(i-64)]^=1
 need(compare(test)!=expect,f'not detected: {i}')
print('Rejected with exactly 12 Windows snapshot-text and corresponding return-length differences. All 92 mutations discriminated. No 1117 marker.')

