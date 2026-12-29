"""Run from the repository root with clang and ld.lld on PATH."""
import subprocess, tempfile, shutil
from pathlib import Path
with tempfile.TemporaryDirectory() as tmp:
    path=Path(tmp)
    for section,limit,expected in [('text',0x40000,'i386 UI code overflow'),('bss',0x10000,'i386 UI data overflow')]:
        for n in (limit,limit+1):
            asm=path/'test.s'
            asm.write_text(f'.{section}\n.space {n}\n')
            subprocess.run(['clang','--target=i386-unknown-none-elf','-c',asm,'-o',path/'test.o'],check=True)
            result=subprocess.run([shutil.which('ld.lld') or shutil.which('ld.lld.exe'),'-m','elf_i386','--oformat=binary','-T','user/windows8/controls36.ld',path/'test.o','-o',path/'test.bin'],capture_output=True,text=True)
            if n==limit:
                if result.returncode:raise RuntimeError(result.stderr)
                print(section,n,'accepted')
            elif result.returncode and expected in result.stderr:print(section,n,expected)
            else:raise RuntimeError('missing boundary rejection '+result.stderr)

