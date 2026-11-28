"""Exercise the production Framework path rule for distinct bundle roots."""
import ctypes as c
from pathlib import Path
import tempfile

from path143_host import Entry, Result, ROOT, command, pinned_tools


def main():
    tools = pinned_tools()
    with tempfile.TemporaryDirectory(prefix="engacer-framework-path-") as folder:
        out = Path(folder)
        obj = out / "policy.obj"
        dll = out / "policy.dll"
        command([tools["clang"], "--target=x86_64-pc-windows-msvc", "-O2",
                 "-DENGINE_M14", "-ffreestanding", "-fno-builtin", "-mno-stack-arg-probe",
                 "-fno-stack-protector", "-Wall", "-Wextra", "-Werror", "-I", ROOT / "include",
                 "-c", ROOT / "tests/m14/path143_host.c", "-o", obj])
        command([tools["lld-link"], "/dll", "/noentry", "/nodefaultlib", f"/out:{dll}", obj])
        loaded = c.CDLL(str(dll))
        normalize = loaded.normalize_host143
        normalize.argtypes = [c.c_char_p, c.c_char_p, c.c_uint, c.c_char_p, c.c_char_p,
                              c.c_char_p, c.POINTER(Entry), c.c_uint, c.POINTER(Result)]
        owners = (b"/Applications/Windows/App-A", b"/Applications/Windows/App-B")
        path = b"/System/Microsoft.NET/Framework64/v4.0.30319/mscoreei.dll"
        gac = b"/assembly/GAC_64/mscorlib/v4.0_4.0.0.0__b77a5c561934e089/mscorlib.dll"
        windows_gac = br"C:\Windows\Microsoft.Net" + gac.replace(b"/", bytes((92,)))
        for owner in owners:
            result = Result()
            for request, expected in [
                (windows_gac, owner + b"/System/Microsoft.NET" + gac),
                (br"c:\windows\microsoft.net\Framework64\v4.0.30319\mscoreei.dll", owner + path),
                (br"C:\Windows\Microsoft.NET\..\System32\mscoree.dll",
                 owner + b"/System/System32/mscoree.dll"),
            ]:
                assert normalize(request, br"C:\Program Files\App", 0, b"/Users/Owner",
                                 owner, br"C:\Program Files\App", None, 0, c.byref(result)) == 0
                assert result.native == expected, (request, result.native)
            assert normalize(br"C:\Windows\Microsoft.NET-other\mscoreei.dll",
                             br"C:\Program Files\App", 0, b"/Users/Owner", owner,
                             br"C:\Program Files\App", None, 0, c.byref(result)) == 5
        path_with_separator = br"C:\Windows\Microsoft.NET\Framework64" + bytes((92,))
        assert normalize(path_with_separator, br"C:\Program Files\App", 2, b"/Users/Owner",
                         owners[0], br"C:\Program Files\App", None, 0, c.byref(result)) == 0
        assert bytes(result.windows)[:len(path_with_separator)*2] == (
            path_with_separator.decode("ascii").encode("utf-16le"))
        del normalize
        c.windll.kernel32.FreeLibrary(c.c_void_p(loaded._handle))
    print("Private Framework path policy passed for two bundle roots.")


if __name__ == "__main__":
    main()
