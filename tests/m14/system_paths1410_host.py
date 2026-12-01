"""Run the path-policy regression with per-app system DLL views."""
from pathlib import Path

source = Path(__file__).with_name("helper_paths147_host.py").read_text(encoding="utf-8")
source = source.replace("stage7/helper-path-host", "stage10/helper-path-host")
source = source.replace("custom=entries):", "custom=entries,product=b'/Applications/Windows/App'):")
source = source.replace("b'/Applications/Windows/App',b'C:", "product,b'C:")
start = source.index("        for leaf in ['other.exe'")
end = source.index("    assert call(", source.index("assert call(", start) + 1)
source = source[:start] + r"""        for app in ('App', 'Other'):
            product = ('/Applications/Windows/' + app).encode()
            code,native,_ = call('C:\\Windows\\' + directory + '\\common.dll',product=product)
            assert code == 0 and native == product.decode() + '/System/' + directory + '/common.dll'
        assert call('C:\\Windows\\' + directory + '\\xcopy.exe:stream')[0] == 50
""" + source[end:]
anchor = "    for tail in"
start = source.index(anchor)
source = source[:start] + r"""
    for name in ('msiexec.exe', 'MSIEXEC.EXE'):
        code, native, _ = call(r'C:\Windows\System32' + chr(92) + name)
        assert code == 0 and native == '/System/Windows/Installer/msiexec.exe'
        code, native, _ = call(r'C:\Windows\SysWOW64' + chr(92) + name)
        assert code == 0 and native.lower().endswith('/system/syswow64/msiexec.exe')
    code, native, _ = call(r'C:\Windows\System32\msiexec.exe.bak')
    assert code == 0 and native.endswith('/System/System32/msiexec.exe.bak')
""" + source[start:]
exec(compile(source, __file__, "exec"))
