"""Check both saved records, run negative controls, optionally repeat from pinned vendor files."""
from pathlib import Path
import copy,hashlib,json,sys,subprocess
root=Path(__file__).resolve().parent
pins={'firefox':'6dc28633cbd77cb1d044f339185cd467dda39397e4bcca942bfb0ddb2360c681',
      'thunderbird':'c65166a95d33b6e8b677f15ab94aebe4c57e50ef3c87ae200e3833a74a33d7fb'}
def need(cond,msg):
 if not cond:raise ValueError(msg)
def check(name,d,v):
 need(v['sha256']==d['sha256']==pins[name] and v['status']=='Valid','origin')
 need(d['template'].split(';')[0]=='x64','template')
 acts=d['actions']
 need(len(acts)==4 and all(row[:2]==['3074','WrappedExe'] for row in acts.values()),'action')
 need([r[0] for r in d['sequence'] if r[0] in acts]==['RunExtractOnly','RunInstallDirName','RunInstallDirPath','RunInstallNoDir'],'sequence')
 need(all(d['properties'][k]=='__DEFAULT__' for k in ['INSTALL_DIRECTORY_PATH','INSTALL_DIRECTORY_NAME','EXTRACT_DIR']),'defaults')
 images=d['images']
 need(len(images)=={'firefox':84,'thunderbird':60}[name],'count')
 for k,x in images.items():
  expected={'x86':('0x14c','0x10b','i386'),'x64':('0x8664','0x20b','x86_64')}[x['architecture']]
  need((x['machine'],x['magic'],x['llvm'])==expected,'headers')
 for k in ['Binary.WrappedExe','payload/setup.exe','payload/core/maintenanceservice_installer.exe','payload/core/uninstall/helper.exe']:
  need(images[k]['architecture']=='x86','helper')
 need(images['payload/core/'+name+'.exe']['architecture']=='x64','application')
for name,pin in pins.items():
 d=json.loads((root/(name+'-llvm.json')).read_bytes())
 v=json.loads((root/(name+'-vendor.json')).read_bytes())
 check(name,d,v)
 for path,val in [(('sha256',),'0'*64),(('actions','RunInstallNoDir',0),'2'),(('images','Binary.WrappedExe','llvm'),'x86_64'),(('images','payload/core/'+name+'.exe','machine'),'0x14c'),(('sequence',),[])]:
  m=copy.deepcopy(d)
  t=m
  for key in path[:-1]:t=t[key]
  t[path[-1]]=val
  try:check(name,m,v)
  except ValueError as e:print(name,'rejected',e)
  else:raise ValueError('mutation accepted')
 if len(sys.argv)>1:
  msi=Path(sys.argv[1])/(name+'.msi')
  with msi.open('rb') as s:need(hashlib.file_digest(s,'sha512').hexdigest()==v['line'].split()[0],'vendor digest')
  found=json.loads(subprocess.check_output([sys.executable,'-B',root/'inventory.py',msi,pin]))
  need(d==found,'replay mismatch')
  print(name,len(found['images']),'images matched after re-extraction')
print('Both inventories checked')
