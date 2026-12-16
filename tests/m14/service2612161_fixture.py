"""Create a synthetic registration-only package. The binary is not a service."""
import msilib as m
from msilib import schema
from pathlib import Path
import secrets, shutil, sys
start="--start" in sys.argv
target=Path("build/2612161-combined/registration-control.msi")
shutil.copyfile("third_party/7zip/7z2606-x64.msi",target)
db=m.OpenDatabase(str(target),m.MSIDBOPEN_TRANSACT)
for table in (schema.ServiceInstall,schema.ServiceControl):
    query=db.OpenView("SELECT `Name` FROM `_Tables` WHERE `Name`='"+table.name+"'")
    query.Execute(None)
    if not query.Fetch():
        table.create(db)
if start:m.add_data(db,"InstallExecuteSequence",[("StopServices",None,1900),("StartServices",None,5900)])
name="Test"+secrets.token_hex(5)
m.add_data(db,"InstallExecuteSequence",[("DeleteServices",None,2000),("InstallServices",None,5800)])
m.add_data(db,"ServiceInstall",[("Registration",name,"Registration control",16,3,1,None,None,None,None,None,"CmdLine","Demand-start test")])
m.add_data(db,"ServiceControl",[("Removal",name,163 if start else 128,None,1,"CmdLine")])
db.Commit()
target.with_suffix(".txt").write_text(name,encoding="ascii")
print(name)
