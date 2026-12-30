from pathlib import Path
import subprocess,sys,tempfile,hashlib,json,re
w=Path(__file__).parent
ref=json.loads((w/'reference.json').read_bytes())
def sha(path):
 with path.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
def extract(path,name,folder):
 subprocess.run([sys.argv[2],'x','-y',path,name,'-o'+str(folder)],stdout=subprocess.DEVNULL,check=True)
msi=Path(sys.argv[1])
assert sha(msi)==ref['msi']
with tempfile.TemporaryDirectory(dir=w) as t:
 extract(msi,'Binary.WrappedExe',t)
 exe=Path(t)/'Binary.WrappedExe'
 assert sha(exe)==ref['stream']
 extract(exe,'core/mozglue.dll',t)
 binary=Path(t)/'core/mozglue.dll'
 assert sha(binary)==ref['items']['core/mozglue.dll']['sha256']
 dis=subprocess.check_output(['llvm-objdump','--disassemble','--no-show-raw-insn',binary],text=True)
 lines={int(m[1],16):m[2].strip() for m in re.finditer(r'(?m)^([a-f0-9]+):(.+)$',dis)}
 assert re.search(r'cmpw\s+\$0x5a4d, \(%rax\)',lines[0x180066587],re.I)
 if len(sys.argv)>3:
    p=(Path(sys.argv[3])/'user/windows8/providers145.inc').read_text()
    assert re.findall('"([^"]*)"',p.split('provider_names145[]=')[1].splitlines()[0])[30]=='ntdll.dll'
    print('Matching provider ID 30')
 print('Signature comparison at calculated RVA 0x66587')
