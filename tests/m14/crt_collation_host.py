import ctypes as c
import json, random, re, subprocess, tempfile
from pathlib import Path
src = Path("user/windows8/crt-strings1413.inc").read_text() + Path("user/windows8/api.c").read_text()
names = ("f_isupper", "f_tolower", "f__strnicoll", "f__stricmp", "crt_wide_compare1413", "f__wcsncoll", "f__wcsnicoll", "f__wcsicoll", "f_wcscoll", "f_atoi")
pattern = lambda name: rf"(?m)^static [^\n]*\b{name}\([^\n]*\)\s*\{{(?:[^\n]*\}}$|[\s\S]*?^\}})"
body = "\n".join(re.search(pattern(name),src).group().replace("static ", "__declspec(dllexport) ",1) for name in names)
with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as d:
    p=Path(d)
    (p/"probe.c").write_text("#include <stdint.h>\n#include <stddef.h>\n#define MS\ntypedef uint16_t WCHAR; static int e; static int *f__errno(void){return &e;}\n"+body)
    subprocess.run(["clang","--target=x86_64-pc-windows-msvc","-c","-O2","-ffreestanding",str(p/"probe.c"),"-o",str(p/"probe.obj")],check=True)
    subprocess.run(["lld-link","/dll","/noentry","/nodefaultlib","/out:"+str(p/"probe.dll"),str(p/"probe.obj")],check=True)
    candidate=c.CDLL(str(p/"probe.dll")); reference=c.CDLL("msvcrt")
    runs={}
    rng=random.Random(1413268)
    for symbol in ("_strnicmp","_stricoll","_wcsncoll","_wcsnicoll","_wcsicoll","wcscoll","atoi"):
        wide="wcs" in symbol; t=c.c_wchar_p if wide else c.c_char_p
        bounded=symbol in ("_strnicmp","_wcsncoll","_wcsnicoll")
        alt={"_strnicmp":"__strnicoll","_stricoll":"__stricmp"}.get(symbol,"_"+symbol)
        f=getattr(candidate,"f"+alt); g=getattr(reference,symbol)
        f.argtypes=g.argtypes=[t] if symbol=="atoi" else [t,t]+([c.c_size_t] if bounded else [])
        for i in range(600):
            if symbol=="atoi":
                n=rng.randrange(-(10**48),10**48) if i%2 else rng.randrange(-(2**32),2**32)
                args=(rng.choice([b"",b"\t\r ",b"foo "])+str(n).encode()+b"tail",)
            else:
                alphabet=256 if not wide else 65536
                a="".join(chr(rng.randrange(1,alphabet)) for _ in range(rng.randrange(8)))
                b=a if i%3==0 else a[:rng.randrange(len(a)+1)]+chr(rng.randrange(1,alphabet))
                args=(a,b) if wide else (a.encode("latin1"),b.encode("latin1"))
                if bounded: args+= (rng.randrange(10),)
            got=f(*args); expected=g(*args)
            if got!=expected: raise SystemExit(repr((symbol,args,got,expected)))
        runs[symbol]=600
    print(json.dumps({"seed":1413268,"windows_provider":"msvcrt.dll","scope":"C locale, host differential for extracted production C bodies","passed":True,"checks":runs}, indent=2))


