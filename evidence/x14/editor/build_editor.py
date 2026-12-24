"""Recompile the unmodified upstream Win32 editor. No source patches, entry-point overrides or test imports."""
from pathlib import Path
import subprocess as sp,hashlib,struct,json
home=Path(__file__).resolve().parent
src=home/'source'
exe=home/'editor-static.exe'
def build():
    if not __debug__:raise SystemExit('do not use -O')
    upstream={'main.c':'51282d40dfc3813d38bde4cfc90ece0e5dc73680','main.h':'ce7847e4ff36a49a2da813c94b23bd9e3a9066a4','LICENSE':'5a4d3967568048d1cc0d4f0608e6bc2bb706040d'}
    for name,pin in upstream.items():
        data=(src/name).read_bytes()
        assert hashlib.sha1(b'blob '+str(len(data)).encode()+b'\0'+data).hexdigest()==pin,name
    args=['clang.exe','main.c','-o',str(exe),'-O2','-fms-runtime-lib=static','-fuse-ld=lld',
          '-Wl,/subsystem:windows,user32.lib,gdi32.lib,comdlg32.lib,shell32.lib,/timestamp:0']
    sp.run(args,cwd=src,check=True)
    data=exe.read_bytes()
    pe=struct.unpack_from('<I',data,60)[0]
    assert data[pe:pe+6]==b'PE\0\0\x64\x86'
    assert struct.unpack_from('<H',data,pe+24)[0]==523
    assert struct.unpack_from('<H',data,pe+24+68)[0]==2
    print(json.dumps(dict(tool=sp.check_output(['clang.exe','--version']).decode().splitlines()[0],
        original='https://github.com/svedev0/win32-text-editor/tree/33e3029980b5c22101ba512dc03680487b14596b',
        sha256=hashlib.sha256(data).hexdigest(),source=upstream),indent=2))
if __name__=='__main__':build()

