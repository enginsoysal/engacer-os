from pathlib import Path
import hashlib,subprocess,re,json,os
w=Path(__file__).parent
files={}
for name,nums in [('wsock32',[1,2,3,4,5,6,8,9,10,11,12,13,14,15,16,18,19,22,23,51,52,53,54,57,111,112,115,116,151]),('ws2_32',[10])]:
 f=Path(os.environ['WINDIR'])/'System32'/(name+'.dll')
 records=dict(re.findall(r'Ordinal: (\d+)\s+Name: ([A-Za-z0-9_]+)',subprocess.check_output(['llvm-readobj','--coff-exports',f],text=True)))
 files[name]=dict(sha256=hashlib.sha256(f.read_bytes()).hexdigest(),exports={n:records[str(n)] for n in nums})
out=w/'ordinals.json'
if not out.exists():out.write_text(json.dumps(files,indent=2))
else:assert json.loads(out.read_bytes())==json.loads(json.dumps(files))
