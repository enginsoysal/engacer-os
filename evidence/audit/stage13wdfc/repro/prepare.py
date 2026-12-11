import random,os,subprocess
from pathlib import Path
out=Path(__file__).parent
root=Path(os.environ["ENGACER_SOURCE"]) if "ENGACER_SOURCE" in os.environ else Path(__file__).resolve().parents[4]
value=random.Random(762119).randrange(1,0x7ffffff0)
for dll,filename,exports in [
    ("WDFLDR.SYS","wdfldr",("WdfRegisterClassLibrary","WdfVersionBindClass","WdfVersionUnbindClass","WdfVersionBind","WdfVersionUnbind")),
    ("ntoskrnl.exe","fcnotify-ntoskrnl",("DbgPrintEx","IofCompleteRequest")),
    ("kernel32.dll","fcnotify-kernel32",("WriteFile","GetStdHandle","ExitProcess")),
    ("engacerdriver.dll","fcnotify-engacerdriver",("EngacerDriverControlW",)),
]:
    definition=out/f"{filename}.def"
    definition.write_text("LIBRARY "+dll+"\nEXPORTS\n"+"\n".join(exports)+"\n")
    subprocess.run(["lld-link","/lib","/machine:x64","/def:"+str(definition),"/out:"+str(out/f"{filename}.lib")],check=True)
for component,artifact,link in [
    ("driver","FeatureNotify.sys",["/subsystem:native","/driver","/entry:DriverEntry","/fixed:no",str(out/"fcnotify-ntoskrnl.lib"),str(out/"wdfldr.lib")]),
    ("caller","FeatureNotify.exe",["/subsystem:console","/entry:entry",str(out/"fcnotify-kernel32.lib"),str(out/"fcnotify-engacerdriver.lib")])
]:
    obj=out/f"fcnotify-{component}.obj"
    subprocess.run(["clang","--target=x86_64-pc-windows-msvc","-std=c17","-O2","-ffreestanding","-fno-builtin",
                    "-fno-stack-protector","-Wall","-Wextra","-Werror",f"-DFEATURE_ID={value}u",
                    "-I",str(root/"include"),"-c",str(out/f"fcnotify-{component}.c"),"-o",str(obj)],check=True)
    subprocess.run(["lld-link","/nodefaultlib","/timestamp:0","/out:"+str(out/artifact),str(obj),*link],check=True)
print(value)
