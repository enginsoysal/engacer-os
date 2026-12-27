from pathlib import Path
import json
w=Path(__file__).resolve().parent
f=json.loads((w/'fixtures.json').read_bytes())
d=json.loads((w/'trial/observation.json').read_bytes())
for label in ['control','new','cold','old','fresh','peer5']:
    key='b' if label.startswith('peer') else 'a1'
    b=bytes.fromhex(d[label]['disk']['hashes']['/Data/Windows/InstallGenerations/'+f[key]['product']]['hex'])
    (w/'trial'/(label+'.bin')).write_bytes(b)

