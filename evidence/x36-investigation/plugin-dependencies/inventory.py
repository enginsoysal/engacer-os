from pathlib import Path
import tempfile,subprocess,re
root=Path(__file__).parent
records=[]
counts=[]
for f in sorted((root.parent/'localui-native/vendor').glob('*/*-imports.log')):
    rows=[]
    for line in f.read_text().splitlines():
        if line.startswith('  Name: '):library=line.split()[1]
        if line.startswith('  Symbol: '):rows.append((library,line.split()[1]))
    records.extend(rows)
    counts.append(len(rows))
if sorted(counts)!=[8,46,78,78]:raise ValueError('missing inventory')
records=[sorted(set(records))]
test=Path('tests/m14/x36_crt_imports.py')
# Use the same host compiler and current production resolver as the PE check.
import sys,runpy
with tempfile.TemporaryDirectory() as work:
    src=Path(work)/'inventory.py'
    s=test.read_text()
    s=s[:s.index('    for path in inputs:')]+'''
    missing=0
    for lib,sym in records[0]:
        p=subprocess.run([d/'check.exe',lib,sym],capture_output=True,text=True)
        if p.returncode==2:
            missing+=1
            print('unresolved',lib,sym)
        elif p.returncode==0:print(p.stdout.strip())
        else:p.check_returncode()
    print('Total unresolved',missing,'of',len(records[0]))
'''
    src.write_text(s)
    sys.argv=[str(src),'--inventory','supplier import lists']
    runpy.run_path(str(src),init_globals={'records':records})


