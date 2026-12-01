"""Create a local MSI fixture with authored private environment effects."""
import os
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[2]
SCRIPT = r'''
$ErrorActionPreference = 'Stop'
Copy-Item -LiteralPath $env:ENGACER_MSI_ENV_SOURCE -Destination $env:ENGACER_MSI_ENV_OUTPUT -Force
$installer = New-Object -ComObject WindowsInstaller.Installer
$db = $installer.OpenDatabase($env:ENGACER_MSI_ENV_OUTPUT, 1)
$files = $db.OpenView('SELECT `Component_` FROM `File`')
$files.Execute()
$component = $files.Fetch().StringData(1)
$files.Close()
if ($component -cnotmatch '^[A-Za-z0-9_.]+$') { throw 'Unexpected fixture component identifier' }
$queries = @(
    'CREATE TABLE `Environment` (`Environment` CHAR(72) NOT NULL, `Name` CHAR(255) NOT NULL, `Value` CHAR(255), `Component_` CHAR(72) NOT NULL PRIMARY KEY `Environment`)',
    ('INSERT INTO `Environment` (`Environment`,`Name`,`Value`,`Component_`) VALUES (''PrivateUser'',''=-EngacerBundleVariable'',''msi-user-value'',''{0}'')' -f $component),
    ('INSERT INTO `Environment` (`Environment`,`Name`,`Value`,`Component_`) VALUES (''PrivateMachineAppend'',''=-*EngacerBundlePath'',''[~];app-tail'',''{0}'')' -f $component),
    ('INSERT INTO `Environment` (`Environment`,`Name`,`Value`,`Component_`) VALUES (''PrivateMachinePrefix'',''=-*EngacerBundlePrefix'',''app-head;[~]'',''{0}'')' -f $component),
    'INSERT INTO `InstallExecuteSequence` (`Action`,`Sequence`) VALUES (''RemoveEnvironmentStrings'',3301)',
    'INSERT INTO `InstallExecuteSequence` (`Action`,`Sequence`) VALUES (''WriteEnvironmentStrings'',5201)'
)
if ($env:ENGACER_MSI_ENV_DEPENDENCY -eq '1') {
    $queries += 'DELETE FROM `Shortcut`'
}
if ($env:ENGACER_MSI_EMPTY_FOLDER -eq '1') {
    $dirs = $db.OpenView('SELECT `Component`, `Directory_` FROM `Component`')
    $dirs.Execute()
    $parent = ''
    while ($row = $dirs.Fetch()) {
        if ($row.StringData(1) -ceq $component) { $parent = $row.StringData(2); break }
    }
    $dirs.Close()
    if ($parent -cnotmatch '^[A-Za-z0-9_.]+$') { throw 'Unexpected fixture parent directory' }
    $queries += @(
        ('INSERT INTO `Directory` (`Directory`,`Directory_Parent`,`DefaultDir`) VALUES (''EngacerEmptyFolder'',''{0}'',''OwnedEmpty'')' -f $parent),
        'CREATE TABLE `CreateFolder` (`Directory_` CHAR(72) NOT NULL, `Component_` CHAR(72) NOT NULL PRIMARY KEY `Directory_`, `Component_`)',
        ('INSERT INTO `CreateFolder` (`Directory_`,`Component_`) VALUES (''EngacerEmptyFolder'',''{0}'')' -f $component)
    )
    $sequence = $db.OpenView('SELECT `Action` FROM `InstallExecuteSequence`')
    $sequence.Execute()
    $hasAction = $false
    while ($row = $sequence.Fetch()) {
        if ($row.StringData(1) -ceq 'CreateFolders') { $hasAction = $true; break }
    }
    if (!$hasAction) {
        $queries += 'INSERT INTO `InstallExecuteSequence` (`Action`,`Sequence`) VALUES (''CreateFolders'',3701)'
    }
    $sequence.Close()
}
foreach ($sql in $queries) {
    $view = $db.OpenView($sql)
    $view.Execute()
    $view.Close()
}
$db.Commit()
[void][Runtime.InteropServices.Marshal]::FinalReleaseComObject($db)
'''


def build(output, *, dependency=False, empty_folder=False):
    output = Path(output).resolve()
    subprocess.run(["pwsh", "-NoProfile", "-NonInteractive", "-Command", SCRIPT], check=True,
                   env=dict(os.environ, ENGACER_MSI_ENV_SOURCE=str(ROOT / "third_party/7zip/7z2606-x64.msi"),
                            ENGACER_MSI_ENV_OUTPUT=str(output), ENGACER_MSI_ENV_DEPENDENCY=str(int(dependency)),
                            ENGACER_MSI_EMPTY_FOLDER=str(int(empty_folder))))
    return output



def build_extended_fat(output):
    import struct
    from tempfile import TemporaryDirectory

    output = Path(output).resolve()
    script = r"""
$ErrorActionPreference = 'Stop'
Copy-Item -LiteralPath $env:ENGACER_MSI_ENV_SOURCE -Destination $env:ENGACER_MSI_ENV_OUTPUT -Force
$installer = New-Object -ComObject WindowsInstaller.Installer
$db = $installer.OpenDatabase($env:ENGACER_MSI_ENV_OUTPUT, 1)
$row = $installer.CreateRecord(2)
$row.StringData(1) = 'EngacerExtendedFatFixture'
$row.SetStream(2, $env:ENGACER_MSI_TEST_STREAM)
$view = $db.OpenView('INSERT INTO `_Streams` (`Name`,`Data`) VALUES (?,?)')
$view.Execute($row)
$view.Close()
$db.Commit()
"""
    with TemporaryDirectory() as work:
        stream = Path(work) / "data.bin"
        with stream.open("wb") as file:
            file.truncate(8 * 1024 * 1024)
        subprocess.run(["pwsh", "-NoProfile", "-NonInteractive", "-Command", script], check=True,
                       env=dict(os.environ, ENGACER_MSI_ENV_SOURCE=str(ROOT / "third_party/7zip/7z2606-x64.msi"),
                                ENGACER_MSI_ENV_OUTPUT=str(output), ENGACER_MSI_TEST_STREAM=str(stream)))
    with output.open("rb") as file:
        header = file.read(512)
    assert 8 * 1024 * 1024 < output.stat().st_size <= 16 * 1024 * 1024
    assert struct.unpack_from("<I", header, 72)[0] > 0
    return output


def build_probe(out, *, library=False, removed=False, library_only=False):
    import sys
    sys.path.insert(0, str(ROOT / "tools/build"))
    from m1 import command, pinned_tools

    tools = pinned_tools()
    source = out / "environment-reader.c"
    source.write_text(r'''
#include <stdint.h>
typedef uint16_t W;
__declspec(dllimport) unsigned GetEnvironmentVariableW(const W *, W *, unsigned);
__declspec(dllimport) uint64_t GetStdHandle(unsigned);
__declspec(dllimport) int WriteFile(uint64_t,const void *,unsigned,unsigned *,void *);
__declspec(dllimport) void ExitProcess(unsigned);
#ifdef TEST_DEPENDENCY_LIBRARY
__declspec(dllimport) uint64_t LoadLibraryExW(const W *, uint64_t, unsigned);
__declspec(dllimport) void *GetProcAddress(uint64_t,const char *);
#endif
static void check(const W *name,const W *expected,unsigned code){
 W value[64];unsigned count=0;
 while(expected[count])++count;
 if(GetEnvironmentVariableW(name,value,64)!=count)ExitProcess(code);
 for(unsigned i=0;i<=count;++i)if(value[i]!=expected[i])ExitProcess(code);
}
void entry(void){
#ifdef TEST_REMOVED_DEPENDENCY
 W value[64];
 if(GetEnvironmentVariableW(L"EngacerBundleVariable",value,64))ExitProcess(71);
 if(LoadLibraryExW(L"7z.dll",0,0x800))ExitProcess(75);
#else
#ifndef TEST_LIBRARY_ONLY
 check(L"EngacerBundleVariable",L"msi-user-value",71);
 check(L"EngacerBundlePath",L"app-tail",72);
 check(L"EngacerBundlePrefix",L"app-head",73);
#endif
#ifdef TEST_DEPENDENCY_LIBRARY
 uint64_t module=LoadLibraryExW(L"7z.dll",0,0x800);
 if(!module||!GetProcAddress(module,"CreateObject"))ExitProcess(75);
#endif
#endif
 static const char message[]="M1412_MSI_PRIVATE_ENVIRONMENT_PASS\n";
 static const char *volatile relocated=message;
 unsigned written=0;
 if(!WriteFile(GetStdHandle((unsigned)-11),relocated,sizeof(message)-1,&written,0))ExitProcess(74);
 ExitProcess(0);
}
''', encoding="ascii")
    definition = out / "environment-reader.def"
    definition.write_text("LIBRARY kernel32.dll\nEXPORTS\nGetEnvironmentVariableW\nGetStdHandle\nWriteFile\nExitProcess\nLoadLibraryExW\nGetProcAddress\n",
                          encoding="ascii")
    lib, obj, exe = (source.with_suffix(ext) for ext in (".lib", ".obj", ".exe"))
    command([tools["lld-link"], "/lib", "/machine:x64", f"/def:{definition}", f"/out:{lib}"])
    command([tools["clang"], "--target=x86_64-pc-windows-msvc", "-ffreestanding", "-fno-builtin",
             "-fno-stack-protector", "-O2", *(["-DTEST_DEPENDENCY_LIBRARY"] if library or removed or library_only else []),
             *(["-DTEST_REMOVED_DEPENDENCY"] if removed else []),
             *(["-DTEST_LIBRARY_ONLY"] if library_only else []),
             "-c", source, "-o", obj])
    command([tools["lld-link"], "/nodefaultlib", "/subsystem:console", "/entry:entry", "/dynamicbase", "/fixed:no",
             "/timestamp:0", f"/out:{exe}", obj, lib])
    return exe
