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
 out=subprocess.check_output(['llvm-objdump','--disassemble','--no-show-raw-insn','--start-address=0x140062050','--stop-address=0x140062056',binary],text=True)
 assert re.search(r'140062050:.*jmpq.*0x14006fd08',out)
 dis=subprocess.check_output(['llvm-objdump','--disassemble','--no-show-raw-insn',binary],text=True)
 assert re.search(r'140022b09:.*callq.*0x140022bb0.*\n140022b0e:',dis)
 assert re.search(r'140022bc4:.*jmp.*0x140062050',dis)
 found=None
 imports=subprocess.check_output(['llvm-readobj','--coff-imports',binary],text=True)
 for block in re.findall(r'Import \{(.*?)\}',imports,re.S):
    if not 'ImportAddressTableRVA:' in block:continue
    names=re.findall(r'Symbol: (\S+)',block)
    base=int(re.search(r'ImportAddressTableRVA: (0x\w+)',block)[1],16)
    if base<=0x6fd08<base+len(names)*8:found=re.search(r'Name: (\S+)',block)[1]+'!'+names[(0x6fd08-base)//8]
 assert found=='ntdll.dll!RtlRunOnceExecuteOnce'
 print(found)
