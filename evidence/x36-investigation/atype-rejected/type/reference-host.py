from pathlib import Path
import hashlib,os,subprocess,re,json,struct
rows=[]
for d in ['SysWOW64','System32']:
 p=Path(os.environ['SystemRoot'])/d/'msvcrt.dll'
 data=p.read_bytes()
 off=struct.unpack_from('<I',data,60)[0]
 arch=hex(struct.unpack_from('<H',data,off+4)[0])
 symbols=subprocess.check_output(['llvm-readobj','--coff-exports',str(p)],text=True)
 entries={}
 for name in ['__set_app_type','_amsg_exit','_set_error_mode','__get_app_type','_query_app_type']:
    entries[name]=re.findall(r'Ordinal:\s*(\d+)\s*Name: '+name+r'\s+RVA:\s*(0x[0-9A-Fa-f]+)',symbols)
    assert symbols.count('Name: '+name+'\n')==len(entries[name])
 version=subprocess.check_output(['powershell','-NoProfile','-Command',"(Get-Item -LiteralPath '"+str(p)+"').VersionInfo.FileVersion"],text=True).strip()
 rows.append(dict(folder=d,module=p.name,version=version,machine=arch,sha256=hashlib.sha256(data).hexdigest(),total=symbols.count('Export {'),symbols=entries))
print(json.dumps(rows,indent=2))
