"""Exercise the MSI install command subset used for owner-bound chain requests."""
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[2]
with TemporaryDirectory() as work:
    source = Path(work) / "check.c"
    source.write_text(r'''
#include <engine/win-msi-command1412.h>
#include <assert.h>
#include <string.h>

int main(void) {
    win_msi_command1412 command;
    const char input[] = "\"C:\\Windows\\System32\\msiexec.EXE\" /i \"C:\\App Temp\\Core.MSI\" /qn "
                         "/norestart INSTALLLEVEL=3 COMPANYNAME=\"A B\"";
    assert(win_msi_install_command1412(input,sizeof(input),&command));
    assert(!strcmp(command.package,"C:\\App Temp\\Core.MSI"));
    assert(command.quiet && command.no_restart && command.property_count == 2);
    assert(!strcmp(command.properties + sizeof("INSTALLLEVEL=3"),"COMPANYNAME=A B"));
    const char *invalid[] = {
        "other.exe /i setup.msi", "msiexec /x setup.msi", "msiexec /i setup.msi /forcerestart",
        "msiexec /package \"unclosed.msi", "msiexec /i package.msp",
        "msiexec /i one.msi /package two.msi", "msiexec /qn",
        "msiexec /i setup.msi INSTALLLEVEL=1 INSTALLLEVEL=2", "msiexec /i setup.msi notPublic=1"
    };
    for (unsigned i=0;i<sizeof(invalid)/sizeof(*invalid);++i)
        assert(!win_msi_install_command1412(invalid[i],strlen(invalid[i])+1,&command));
    assert(!win_msi_install_command1412(input,sizeof(input)-1,&command));
    return 0;
}
''', encoding="ascii")
    executable = Path(work) / "check.exe"
    subprocess.run(["clang", "-std=c17", "-Wall", "-Wextra", "-Werror",
                    "-Iinclude", str(source), "-o", str(executable)], cwd=ROOT, check=True)
    subprocess.run([str(executable)], check=True)
print("MSI command parsing passed quoted paths and properties and refused conflicting requests.")
