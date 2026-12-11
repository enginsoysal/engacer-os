from pathlib import Path
import os,subprocess
root=Path(os.environ["ENGACER_SOURCE"]) if "ENGACER_SOURCE" in os.environ else Path(__file__).resolve().parents[4]
for dll,exports in {
 "kernel32.dll":"WriteFile GetStdHandle ExitProcess",
 "advapi32.dll":"RegCreateKeyExW RegOpenKeyExW RegQueryValueExW RegSetValueExW RegCloseKey",
 "engacerdriver.dll":"EngacerDriverControlW",
 "ntoskrnl.exe":"IofCompleteRequest DbgPrintEx",
 "wdfldr.sys":"WdfVersionBind @7 NONAME\nWdfVersionUnbind @9 NONAME",
}.items():
 name=dll.split(".")[0]
 content=exports if name=="wdfldr" else "\n".join(exports.split())
 Path(name+".def").write_text("LIBRARY "+dll+"\nEXPORTS\n"+content+"\n")
 subprocess.run(["lld-link","/lib","/machine:x64","/def:"+name+".def","/out:"+name+".lib"],check=True)
for component,opts,artifact in [
 ("caller",["/subsystem:console","/entry:entry","kernel32.lib","engacerdriver.lib","advapi32.lib"],"Kmdf.exe"),
 ("driver",["/subsystem:native","/driver","/entry:DriverEntry","/fixed:no","ntoskrnl.lib","wdfldr.lib"],"Kmdf.sys"),
]:
 subprocess.run(["clang","--target=x86_64-pc-windows-msvc","-std=c17","-O2","-ffreestanding","-fno-builtin",
                 "-fno-stack-protector","-Wall","-Wextra","-Werror","-I",str(root/"include"),"-c",component+".c","-o",component+".obj"],check=True)
 subprocess.run(["lld-link","/nodefaultlib","/timestamp:0","/out:"+artifact,component+".obj",*opts],check=True)
