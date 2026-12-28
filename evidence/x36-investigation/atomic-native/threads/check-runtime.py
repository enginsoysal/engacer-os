from pathlib import Path
import hashlib,json,sys
w=Path(__file__).parent
exe=Path(sys.argv[1]).read_bytes()
stamp=json.loads((w/'native.json').read_bytes())
digest=hashlib.sha256(exe).hexdigest()
assert digest==stamp['runtime']['/System/Windows/runtime8.elf']
assert exe[:5]==b'\x7fELF\x02' and exe[18:20]==b'\x3e\x00'
positions={}
for op in ('Exchange','CompareExchange','Increment','Decrement','ExchangeAdd'):
    name='Interlocked'+op
    positions[name]=exe.index(name.encode()+b'\0')
print('x86_64',digest,positions)
if '--save' in sys.argv:(w/'runtime-check.json').write_text(json.dumps(dict(sha256=digest,offsets=positions),indent=2))
else:assert json.loads((w/'runtime-check.json').read_bytes())==dict(sha256=digest,offsets=positions)

