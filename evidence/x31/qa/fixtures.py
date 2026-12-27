from pathlib import Path
import tempfile,subprocess,secrets,hashlib,json
import uuid
w=Path(__file__).resolve().parent
def run(*a,**kw):return subprocess.run(list(map(str,a)),check=True,**kw)
def sha(b):return hashlib.sha256(b).hexdigest()
def build(tmp,name,index):
    import struct
    rel=name+'.exe' if index else 'Demo.exe'
    exe=tmp/rel
    obj=tmp/'probe.obj'
    target='i686' if index else 'x86_64'
    options=['-I',str(tmp)]
    link=[]
    for library,exports in [('KERNEL32','ExitProcess@4 GetCurrentProcessId@0 CreateFileW@28 WriteFile@20 CloseHandle@4 GetStdHandle@4 CreateProcessW@40 WaitForSingleObject@8 GetExitCodeProcess@8 GetLastError@0 CreateEventW@16 GetCommandLineW@0'),
                            ('ADVAPI32','RegOpenKeyExW@20 RegQueryValueExW@24 RegCreateKeyExW@36 RegSetValueExW@24 RegCloseKey@4')]:
        defs=tmp/(library+'.def')
        lib=tmp/(library+'.lib')
        defs.write_text('LIBRARY '+library+'.dll\nEXPORTS\n'+'\n'.join(e if index else e.split('@')[0] for e in exports.split())+'\n')
        run('llvm-dlltool','--kill-at','-m','i386' if index else 'i386:x86-64','-d',defs,'-l',lib)
        link.append(lib)
    run('clang','--target='+target+'-pc-windows-msvc','-ffreestanding','-fno-builtin','-fno-stack-protector','-Wall','-Werror','-O2',*options,'-c',w/'probe.c','-o',obj)
    run('lld-link','/entry:entry','/subsystem:console','/nodefaultlib','/timestamp:0','/dynamicbase','/fixed:no','/out:'+str(exe),obj,*link)
    b=exe.read_bytes()
    offset=struct.unpack_from('<I',b,60)[0]
    assert b[offset:offset+4]==b'PE\0\0'
    machine=struct.unpack_from('<H',b,offset+4)[0]
    assert machine==(0x14c if index else 0x8664)
    return rel

def root(b):
    digest=hashlib.sha256(b).digest()
    val=bytearray(hashlib.sha256(b'Engacer standalone EXE\0/Users/Owner\0'+digest).digest()[:16])
    val[6]=val[6]&15|128
    val[8]=val[8]&63|128
    return '{'+str(uuid.UUID(bytes=bytes(val))).upper()+'}'
def package(tmp,name,key):
    demo=(tmp/build(tmp,name,0)).read_bytes()
    def array(var,data):return 'static const B '+var+'[]={'+','.join(map(str,data))+'};\n'
    (tmp/'payload.h').write_text(array('payload',demo)+array('challenge',key)+'#define DELAY '+('8000' if name=='a' else '120000')+'\n')
    installer=(tmp/build(tmp,name,1)).read_bytes()
    return dict(product=root(installer),value=key.hex(),demo=sha(demo),sha256=sha(installer)),installer,demo
if __name__=='__main__':
    out=w/'inputs'
    out.mkdir()
    data={}
    for name in ('a','b'):
        with tempfile.TemporaryDirectory() as d:
            data[name],b,demo=package(Path(d),name,secrets.token_bytes(16))
            (out/(name+'.exe')).write_bytes(b)
            (out/'Demo.exe').write_bytes(demo)
    (w/'fixtures.json').write_text(json.dumps(data,indent=2)+'\n')
