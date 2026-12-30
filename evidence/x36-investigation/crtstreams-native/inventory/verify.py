"""Summarize direct imports. Name presence cannot prove actual compatibility."""
from pathlib import Path
import json
p=Path(__file__).parent
doc=json.loads((p/'registered.json').read_bytes())
files=json.loads((p/'imports.json').read_bytes())
def report(name):
    src=files[name]['imports']
    classifications=doc['data'][name]
    absent=[];refused=[];total=0
    for contract,entries in src.items():
        if not contract.startswith('Import '):continue
        status=classifications[contract]['status']
        if sorted(entries)!=sorted(n for group in status.values() for n in group):
            raise ValueError('incomplete classification '+name+' '+contract)
        total+=len(entries)
        absent.extend(status.get('name-absent-from-runtime',[]))
        refused.extend(status.get('explicit-guard',[]))
    return total,len(absent),len(refused)
for name in ['core/msvcp140.dll','core/mozglue.dll','core/firefox.exe','core/default-browser-agent.exe']:
    print(name,report(name))
if report('core/msvcp140.dll')!=(185,36,8):raise ValueError('changed static profile')
