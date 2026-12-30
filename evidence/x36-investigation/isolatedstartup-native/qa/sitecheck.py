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
 extract(exe,'core/firefox.exe',t)
 binary=Path(t)/'core/firefox.exe'
 assert sha(binary)==ref['items']['core/firefox.exe']['sha256']
 out=subprocess.check_output(['llvm-objdump','--disassemble','--no-show-raw-insn','--start-address=0x1400620d0','--stop-address=0x1400620d6',binary],text=True)
 assert re.search(r'1400620d0:.*jmpq.*0x14006fd48',out)
 dis=subprocess.check_output(['llvm-objdump','--disassemble','--no-show-raw-insn',binary],text=True)
 assert re.search(r'1400281a1:.*callq.*0x1400620d0.*\n1400281a6:',dis)
 result={}
 imports=subprocess.check_output(['llvm-readobj','--coff-imports',binary],text=True)
 for block in re.findall(r'Import \{(.*?)\}',imports,re.S):
    if not 'ImportAddressTableRVA:' in block:continue
    names=re.findall(r'Symbol: (\S+)',block)
    base=int(re.search(r'ImportAddressTableRVA: (0x\w+)',block)[1],16)
    if base<=0x6fd48<base+len(names)*8:result['caller']=re.search(r'Name: (\S+)',block)[1]+'!'+names[(0x6fd48-base)//8]
    if 'GetProcessMitigationPolicy' in names:result['policy']=hex(base+8*names.index('GetProcessMitigationPolicy'))
 assert result=={'caller':'ntdll.dll!memset','policy':'0x70010'}
 print(result)
