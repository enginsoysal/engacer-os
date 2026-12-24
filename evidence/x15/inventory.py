"""Read trusted, pinned vendor MSIs on Windows with Python 3.12 and 7-Zip. No installer is launched."""
import _msi,hashlib,json,sys,struct,subprocess,tempfile
from pathlib import Path
def sha(f):
 with f.open('rb') as s:return hashlib.file_digest(s,'sha256').hexdigest()
def pe(f):
 with f.open('rb') as s:
  if s.read(2)!=b'MZ':raise ValueError(f.name)
  s.seek(60)
  s.seek(int.from_bytes(s.read(4),'little'))
  signature,machine=struct.unpack('<4sH',s.read(6))
  s.seek(18,1)
  magic=struct.unpack('<H',s.read(2))[0]
  if signature!=b'PE\0\0':raise ValueError('PE signature')
  arch={(332,267):'x86',(34404,523):'x64'}[machine,magic]
  headers=subprocess.check_output(['llvm-readobj','--file-header',str(f)]).splitlines()
  expected={'x86':b'Arch: i386','x64':b'Arch: x86_64'}[arch]
  if expected not in headers:raise ValueError('LLVM disagreement '+f.name)
  return dict(architecture=arch,llvm=expected.decode().split()[-1],machine=hex(machine),magic=hex(magic),bytes=f.stat().st_size,sha256=sha(f))
def rows(db,name):
 v=db.OpenView('SELECT * FROM '+name)
 v.Execute(None)
 while r:=v.Fetch():yield [r.GetString(i+1) for i in range(r.GetFieldCount())]
def inventory(msi,seven):
 db=_msi.OpenDatabase(str(msi),0)
 prop=dict(rows(db,'Property'))
 seq=sorted(rows(db,'InstallExecuteSequence'),key=lambda a:int(a[2]))
 actions={r[0]:r[1:] for r in rows(db,'CustomAction')}
 result=dict(sha256=sha(msi),bytes=msi.stat().st_size,template=db.GetSummaryInformation(0).GetProperty(7).decode(),properties=prop,actions=actions,sequence=seq,images={})
 with tempfile.TemporaryDirectory() as t:
  root=Path(t)
  def extract(f,dest,member=None):
   subprocess.run([seven,'x','-y',str(f),'-o'+str(dest)]+([member] if member else []),stdout=subprocess.DEVNULL,check=True)
  streams={r[1] for r in actions.values() if int(r[0])&63==2}
  if streams!={'WrappedExe'}:raise ValueError(streams)
  member='Binary.WrappedExe'
  extract(msi,root,member)
  result['images'][member]=pe(root/member)
  extract(root/member,root/'payload')
  for f in sorted((root/'payload').rglob('*')):
   if not f.is_file():continue
   with f.open('rb') as s:mz=s.read(2)==b'MZ'
   if mz:result['images'][f.relative_to(root).as_posix()]=pe(f)
   elif f.suffix.lower() in ('.exe','.dll'):raise ValueError(f)
   if f.suffix.lower()=='.exe' and b'Type = Nsis' in subprocess.check_output([seven,'l',str(f)]):
    extract(f,root/'nsis'/f.relative_to(root/'payload'))
  for f in sorted((root/'nsis').rglob('*')):
   if f.is_file():
    with f.open('rb') as s:mz=s.read(2)==b'MZ'
    if mz:result['images'][f.relative_to(root).as_posix()]=pe(f)
 return result
if __name__=='__main__':
 msi=Path(sys.argv[1]).resolve()
 if sha(msi)!=sys.argv[2]:raise ValueError('input digest mismatch')
 out=inventory(msi,sys.argv[3] if len(sys.argv)>3 else r'C:\Program Files\7-Zip\7z.exe')
 print(json.dumps(out,indent=2,sort_keys=True))
