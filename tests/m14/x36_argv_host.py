"""Independent list2cmdline round trips against the production argument splitter."""
import ctypes as ct
import hashlib
from pathlib import Path
import random
import subprocess
import tempfile

header = Path(__file__).resolve().parents[2] / "include/engine/winargv36.h"
print(header.name, hashlib.sha256(header.read_bytes()).hexdigest())
rng = random.Random(360011)
cases = [["x"] * 600, ["x","a"*1197], ["path with space","", '"', '\\', 'a\\"b']]
for _ in range(4096):
    args = ["Program Files\\app.exe"]
    for i in range(rng.randrange(15)):
        args.append("".join(rng.choices('aZ9β雪 \t"\\\\', k=rng.randrange(25))))
    cases.append(args)
with tempfile.TemporaryDirectory() as tmp:
    path = Path(tmp)/"run.c"
    path.write_text(header.read_text()+"""
__declspec(dllexport) unsigned run(char *in,char *out,unsigned short *offset){
 return split_argv36(in,out,offset);
}
""")
    subprocess.run(["clang","-O2","-shared",path,"-o",path.with_suffix(".dll")],cwd=tmp,check=True,stdout=subprocess.PIPE)
    lib=ct.CDLL(str(path.with_suffix(".dll")))
    for args in cases:
        command=subprocess.list2cmdline(args).encode()
        if len(command)>1199:
            raise ValueError("outside profile")
        data=ct.create_string_buffer(b"!"*1201)
        offsets=(ct.c_ushort*601)()
        offsets[600]=65535
        n=lib.run(command,data,offsets)
        if n!=len(args) or offsets[600]!=65535 or data.raw[1200]!=33:
            raise ValueError((n,len(args)))
        actual=[data.raw[o:].split(b"\0",1)[0].decode() for o in offsets[:n]]
        if actual!=args:
            raise ValueError((args,actual))
    import _ctypes
    _ctypes.FreeLibrary(lib._handle)
print(len(cases),"argument vectors matched including both buffer boundaries. Host splitter only.")
