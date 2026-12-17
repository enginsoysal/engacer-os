param([Parameter(Mandatory)][string]$CMake,[Parameter(Mandatory)][string]$Out)
$ErrorActionPreference='Stop'
$Out=(Resolve-Path $Out).Path
$CMake=(Resolve-Path $CMake).Path
$hash=(Get-FileHash $CMake).Hash
if($hash -ne '0041a25845bc8c399b42d20f836616cb0b7020a8605348c089563bbc0c023356'){throw 'Unexpected CMake input'}
$msi=New-Object -ComObject WindowsInstaller.Installer
$db=$msi.OpenDatabase($CMake,0)
$report=[ordered]@{cmake_sha256=$hash.ToLowerInvariant()}
foreach($table in 'CustomAction','InstallExecuteSequence','InstallUISequence','Directory','Component','File'){
    $v=$db.OpenView("SELECT * FROM ``$table``")
    $v.Execute()
    $list=@()
    $count=0
    while($row=$v.Fetch()){
        $count++
        if($table -in 'Directory','Component','File'){continue}
        $fields=if($table -eq 'CustomAction'){4}else{3}
        $list+=,@(1..$fields|ForEach-Object {$row.StringData([int]$_)})
    }
    $report[$table]=if($list.Count){$list}else{$count}
    $v.Close()
}
[void][Runtime.InteropServices.Marshal]::FinalReleaseComObject($db)
$seed='P'+[guid]::NewGuid().ToString('N').Substring(0,12)
$report.seed=$seed
$report.packages=@{}
function Invoke-Change([string]$sql){
    $view=$db.OpenView($sql)
    $view.Execute()
    $view.Close()
    [void][Runtime.InteropServices.Marshal]::FinalReleaseComObject($view)
}
foreach($case in 'include','exclude','unknown','late'){
    $path=Join-Path $Out "$case.msi"
    Copy-Item -LiteralPath "$PSScriptRoot/../../third_party/7zip/7z2606-x64.msi" -Destination $path
    $db=$msi.OpenDatabase($path,1)
    Invoke-Change 'CREATE TABLE `CustomAction` (`Action` CHAR(72) NOT NULL, `Type` SHORT NOT NULL, `Source` CHAR(72), `Target` CHAR(255) PRIMARY KEY `Action`)'
    $kind=if($case -eq 'unknown'){563}else{307}
    $pos=if($case -eq 'late'){810}else{61}
    $expected=if($case -eq 'exclude'){"${seed}xx"}else{"${seed}x"}
    foreach($a in @(
        @('InitValue','FLAG','1','',59),
        @('ClearValue','FLAG','{}','FLAG',60),
        @('AppendValue','RESULT',"[RESULT]${seed}x",'NOT FLAG',$pos),
        @('IgnoredValue','RESULT','wrong','FLAG',62)
    )){
        $name=$a[0]
        Invoke-Change "INSERT INTO ``CustomAction`` (``Action``,``Type``,``Source``,``Target``) VALUES ('$name',$kind,'$($a[1])','$($a[2])')"
        foreach($table in 'InstallExecuteSequence','InstallUISequence'){
            Invoke-Change "INSERT INTO ``$table`` (``Action``,``Condition``,``Sequence``) VALUES ('$name','$($a[3])',$($a[4]))"
        }
    }
    Invoke-Change "UPDATE ``Component`` SET ``Condition``='RESULT = `"$expected`"' WHERE ``Component``='Help'"
    $db.Commit()
    [void][Runtime.InteropServices.Marshal]::FinalReleaseComObject($db)
    $report.packages[$case]=@{sha256=(Get-FileHash $path).Hash.ToLowerInvariant();expected=$expected;kind=$kind;position=$pos}
}
$report|ConvertTo-Json -Depth 8|Set-Content "$Out/inputs.json" -Encoding utf8
