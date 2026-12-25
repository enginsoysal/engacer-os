"""Read independent PE32 metadata and build disposable x86 file-inspection inputs."""
import hashlib, json, secrets, struct, subprocess, sys, tempfile
from pathlib import Path
w=Path(__file__).resolve().parent
sys.path.insert(0,str(w/'packages'))
import pefile
def sha(data):return hashlib.sha256(data).hexdigest()
def run(*a):subprocess.run(list(map(str,a)),check=True)
cases=['alpha','beta','truncated','overlap','badimport','badreloc']
def generate(markers):
    with tempfile.TemporaryDirectory() as d:
        root=Path(d)
        lib=root/'kernel32.lib'
        f=root/'imports.def'
        f.write_text('LIBRARY KERNEL32.dll\nEXPORTS\nExitProcess@4\nGetCurrentProcessId@0\n')
        run('llvm-dlltool','--kill-at','-m','i386','-d',f,'-l',lib)
        output={}
        for i,k in enumerate(cases[:2]):
            obj=root/'object.obj'
            exe=root/'p.exe'
            run('clang','--target=i686-pc-windows-msvc','-ffreestanding','-fno-builtin','-fno-stack-protector','-Wall','-Werror','-O2','-DSECOND='+str(i),'-DMARK='+hex(markers[0]),'-DMARK2='+hex(markers[1]),'-DMARK3='+hex(markers[2]),'-c',w/'probe.c','-o',obj)
            run('lld-link','/entry:entry','/subsystem:console','/nodefaultlib','/timestamp:0','/dynamicbase','/base:'+('0x00400000' if not i else '0x63000000'),'/out:'+str(exe),obj,lib)
            output[k]=exe.read_bytes()
    data=output['beta']
    pe=pefile.PE(data=data)
    def replace(offset,value,length=4):
        return data[:offset]+value.to_bytes(length,'little')+data[offset+length:]
    output['truncated']=data[:-17]
    output['overlap']=replace(pe.sections[2].get_file_offset()+12,pe.sections[1].VirtualAddress)
    output['badimport']=replace(pe.DIRECTORY_ENTRY_IMPORT[0].struct.get_file_offset()+12,pe.OPTIONAL_HEADER.SizeOfImage+64)
    output['badreloc']=replace(pe.DIRECTORY_ENTRY_BASERELOC[0].struct.get_file_offset()+8,0x7123,2)
    return output
if __name__=='__main__':
    markers=[secrets.randbits(32) for i in range(3)]
    result=generate(markers)
    (w/'inputs').mkdir(exist_ok=True)
    for k,b in result.items():
        (w/'inputs'/(k+'.bin')).write_bytes(b)
    (w/'fixtures.json').write_text(json.dumps(dict(markers=markers,hashes={k:sha(b) for k,b in result.items()}),indent=2)+'\n')

