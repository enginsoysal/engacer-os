"""Read MSI database tables using Windows Installer. No action is executed."""
from pathlib import Path
import msilib,sys,json,hashlib
p=Path(sys.argv[1])
with p.open('rb') as f:sha=hashlib.file_digest(f,'sha256').hexdigest()
db=msilib.OpenDatabase(str(p.resolve()),msilib.MSIDBOPEN_READONLY)
def rows(table):
 view=db.OpenView("SELECT * FROM "+table)
 view.Execute(None)
 while True:
  row=view.Fetch()
  if not row:break
  yield row
 view.Close()
actions={}
for row in rows("CustomAction"):
 t=row.GetInteger(2)
 if t&63!=2:continue
 actions[row.GetString(1)]={'type':t,'source':row.GetString(3),'deferred':bool(t&1024),'no_impersonate':bool(t&2048),'unformatted_target_characters':len(row.GetString(4))}
sequence=sorted([dict(name=r.GetString(1),order=r.GetInteger(3)) for r in rows("InstallExecuteSequence")],key=lambda r:r['order'])
print(json.dumps(dict(package=sha,bytes=p.stat().st_size,actions=actions,sequence=sequence,has_install_files=any(r['name']=='InstallFiles' for r in sequence)),indent=2))
