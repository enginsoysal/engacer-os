from pathlib import Path
import tempfile,json,subprocess,re,sys
import wide_fixture,scalar_fixture
if not __debug__:raise RuntimeError('No -O')
w=Path(__file__).parent
rows={}
for kind,module in [('wide',wide_fixture),('scalar',scalar_fixture)]:
    desc=json.loads((w/(kind+'.json')).read_bytes())
    for name,row in desc.items():
        with tempfile.TemporaryDirectory() as d:
            exe,info=module.build(Path(d),name,row.get('seed',row.get('exit')))
            assert all(row[k]==v for k,v in info.items())
            output=subprocess.check_output(['llvm-objdump','-d',str(exe)],text=True)
            xx=[line.strip() for line in output.splitlines() if re.search(r'%xmm\d+',line)]
            assert bool(xx)==(kind=='wide')
            rows[name]=dict(binary=info['binary'],xmmInstructions=len(xx),first=xx[:2])
print(json.dumps(rows,indent=2))
