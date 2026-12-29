from pathlib import Path
import pixels
real=pixels.validate
refused=[]
def observe(folder,stage,seq,expected):
    if folder.name=='pos32':return real(folder,stage,seq,expected)
    try:real(folder,stage,seq,expected)
    except ValueError as exc:
        msg=str(exc)
        if 'expected ' not in msg or ' at ' not in msg or ' in [' not in msg:raise
        refused.append((stage,msg))
        print('REJECTED',msg)
    else:raise ValueError('failure not reproduced')
pixels.validate=observe
import verify
if [stage for stage,msg in refused]!=['run','fresh']:raise ValueError('expected two failures')
print('Both x64 placement failures reproduced. This is not a pass.')

