param([string] $Source,[string] $Destination)
$ErrorActionPreference='Stop'
Copy-Item -LiteralPath $Source -Destination $Destination -Force
$installer=New-Object -ComObject WindowsInstaller.Installer
$db=$installer.OpenDatabase($Destination,1)
$view=$db.OpenView('SELECT `Component`, `Attributes` FROM `Component`')
$view.Execute()
$component=''
while($row=$view.Fetch()){
 if($row.IntegerData(2) -band 256){$component=$row.StringData(1);break}
}
$view.Close()
if($component -cnotmatch '^[A-Za-z0-9_.]+$'){throw 'Missing x64 component'}
$records=@(
 @('EngacerPrivateUsbService','SYSTEM\CurrentControlSet\Enum\USB\VID_0403&PID_6001\EOUSB13','Service','PrivateWinUSB'),
 @('EngacerPrivateUsbClass','SYSTEM\CurrentControlSet\Enum\USB\VID_0403&PID_6001\EOUSB13\Device Parameters','DeviceInterfaceGUID','{564C4C99-1DCC-448E-8802-C0836AE6DA38}'),
 @('EngacerPrivateUsbImage','SYSTEM\CurrentControlSet\Services\PrivateWinUSB','ImagePath','C:\Program Files\7-Zip\winusb.sys')
)
foreach($r in $records){
 $sql='INSERT INTO `Registry` (`Registry`, `Root`, `Key`, `Name`, `Value`, `Component_`) VALUES (''{0}'', 2, ''{1}'', ''{2}'', ''{3}'', ''{4}'')' -f ($r + $component)
 $view=$db.OpenView($sql)
 $view.Execute()
 $view.Close()
}
$db.Commit()
