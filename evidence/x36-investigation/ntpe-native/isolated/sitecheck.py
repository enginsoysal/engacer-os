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
 caller=0x18001cde9
 offset=sorted(lines)
 ip=offset[offset.index(caller)-1]
 print('caller site',hex(ip),lines[ip])
 first=re.search(r'0x([0-9a-f]{9})',lines[ip])
 ptr=int(first[1],16)
 if ptr in lines:
    print('target',hex(ptr),lines[ptr])
    ptr=int(re.search(r'# 0x([0-9a-f]+)',lines[ptr])[1],16)
 off=ptr-0x180000000
 print('IAT',hex(off))
 found=None
 imports=subprocess.check_output(['llvm-readobj','--coff-imports',binary],text=True)
 for block in re.findall(r'Import \{(.*?)\}',imports,re.S):
    if not 'ImportAddressTableRVA:' in block:continue
    names=re.findall(r'Symbol: (\S+)',block)
    base=int(re.search(r'ImportAddressTableRVA: (0x\w+)',block)[1],16)
    if base<=off<base+len(names)*8:found=re.search(r'Name: (\S+)',block)[1]+'!'+names[(off-base)//8]
 assert found=='api-ms-win-core-processthreads-l1-1-0.dll!OpenProcessToken' and off==0xb7800 and ip==0x18001cde3
 print(found)

