from pathlib import Path
import ctypes
import subprocess
import tempfile
import re
root = Path(__file__).resolve().parents[2]
header = (root/'include/engine/profile36.h').read_text()
names = re.findall(r'"(Se\w+Privilege)"', header)
if len(set(names)) != 35:
    raise ValueError(names)
lookup = ctypes.WinDLL("advapi32", use_last_error=True).LookupPrivilegeValueW
lookup.argtypes = [ctypes.c_wchar_p, ctypes.c_wchar_p, ctypes.POINTER(ctypes.c_uint64)]
lookup.restype = ctypes.c_int
checks = []
for name in names:
    ident = ctypes.c_uint64()
    if not lookup(None,name,ctypes.byref(ident)):
        raise ctypes.WinError(ctypes.get_last_error())
    for test in (name,name.lower(),name.upper()):
        checks.append(f' if(profile_luid36((const uint16_t*)L"{test}")!={ident.value})return 1;')
program = """
int main(void){
 unsigned n=9;
""" + "\n".join(checks) + """
 if(profile_luid36((const uint16_t*)L"SeUnknownPrivilege"))return 2;
 if(profile_adjust36(8,0,0,1,0,&n)!=5)return 3;
 if(profile_adjust36(32,1,0,1,4,&n)!=5)return 4;
 if(profile_adjust36(40,1,0,1,3,&n)!=122)return 5;
 if(profile_adjust36(40,1,0,1,4,&n)!=1300||n)return 6;
 if(profile_adjust36(40,1,1,1,4,&n)||n)return 7;
 if(profile_adjust36(32,0,0,0,0,&n)||n)return 8;
 return 0;
}
"""
changes = [("","",0),("return i+2","return i+1",1),("return 0;","return 2;",2),
           ("!(access&32)","!access",3),("previous&&!(access&8)","previous&&!access",4),
           ("capacity<4","capacity<3",5),("0:1300","0:0",6),
           ("disable||!count","!count",7),("disable||!count","disable",8)]
with tempfile.TemporaryDirectory() as work:
    for old,new,status in changes:
        if old and header.count(old)!=1:
            raise ValueError(old)
        Path(work,'probe.c').write_text('#include <stdint.h>\n'+header.replace(old,new)+program)
        subprocess.run(["clang","-std=c11","-Werror","probe.c","-o","probe.exe"],cwd=work,check=True)
        result = subprocess.run([str(Path(work,"probe.exe"))],timeout=10)
        if result.returncode!=status:
            raise ValueError((old,status,result.returncode))
        print("detected" if status else "production",status,old)
print("35 Windows local privilege IDs and 105 case variants. Shared empty-profile logic only. No host privileges changed.")
