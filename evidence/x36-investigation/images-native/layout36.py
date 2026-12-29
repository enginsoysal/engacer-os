"""Verify actual ELF program headers, then force both guards in separate temporary links."""
from pathlib import Path
import shutil,struct,hashlib,subprocess,tempfile,sys
def inspect(data):
 if data[:6]!=b'\x7fELF\x02\x01':raise ValueError('ELF64')
 off=struct.unpack_from('<Q',data,32)[0]
 stride,count=struct.unpack_from('<HH',data,54)
 seen=[]
 for i in range(count):
  kind,flags,start,va,pa,size,mem,align=struct.unpack_from('<II6Q',data,off+i*stride)
  if kind!=1:continue
  if va!=pa or size>mem or start+size>len(data) or va%4096:raise ValueError('header')
  if va<0x580000 and va+mem>0x400000:raise ValueError('PE overlap')
  if seen and va<seen[-1][2]:raise ValueError('segment overlap')
  seen.append((flags,va,va+mem))
 if [r[0] for r in seen]!=[5,4,6]:raise ValueError('permissions')
 for flags,a,b in seen:print('RX' if flags==5 else 'R' if flags==4 else 'RW',hex(a),hex(b))
 return seen
def guards():
 script=Path('kernel/arch/x86_64/linker.ld').read_text()
 with tempfile.TemporaryDirectory() as d:
  p=Path(d)
  for label,extra,bad in [('ordinary',0,False),('text',0x200001,False),('constants',0,True)]:
   (p/'layout.ld').write_text(script.replace('? 0x580000 :','? 0x500000 :') if bad else script)
   (p/'sample.s').write_text('.text\n.global kernel_main\nkernel_main:\nret\n.space %d\n.section .rodata\n.byte 2\n.data\n.byte 3\n'%extra)
   subprocess.run(['clang','--target=x86_64-unknown-none-elf','-c','sample.s','-o','sample.o'],cwd=d,check=True)
   r=subprocess.run([shutil.which('ld.lld'),'--defsym=engacer_fixed_pe_installed=1','-T','layout.ld','sample.o','-o','sample.elf'],cwd=d,capture_output=True,text=True)
   if label=='ordinary':
    r.check_returncode()
    inspect((p/'sample.elf').read_bytes())
   elif r.returncode==0 or ('Kernel '+label) not in r.stderr:raise ValueError(r.stderr)
   print(label,'rejected' if r.returncode else 'accepted')
if __name__=='__main__':
 guards()
 if len(sys.argv)>1:
  data=Path(sys.argv[1]).read_bytes()
  print('input',hashlib.sha256(data).hexdigest())
  inspect(data)

