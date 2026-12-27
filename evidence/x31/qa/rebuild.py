from pathlib import Path
import tempfile,json
from fixtures import package,w
if not __debug__:raise RuntimeError('No -O')
data=json.loads((w/'fixtures.json').read_bytes())
for name in ('a','b'):
    with tempfile.TemporaryDirectory() as d:
        key=bytes.fromhex(data[name]['value'])
        meta,b,demo=package(Path(d),name,key)
        assert meta==data[name]
        assert b==(w/'inputs'/(name+'.exe')).read_bytes()
        assert demo==(w/'inputs/Demo.exe').read_bytes()
        assert b.count(demo)==1 and b.count(key)==1 and key not in demo
        print(name,meta['sha256'],meta['demo'])

