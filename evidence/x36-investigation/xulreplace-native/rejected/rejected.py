from pathlib import Path
import json
w=Path(__file__).parent
s=(w/'linker.log').read_text()
if 'undefined symbol: memcpy' not in s or 'volume.obj:(v6_replace36)' not in s:raise SystemExit('missing diagnosis')
x=(w/'symbols.txt').read_text()
if not all(k in x for k in ('Name: v6_replace36','Name: memcpy','IMAGE_SYM_UNDEFINED')):raise SystemExit('symbols')
if json.loads((w/'native.json').read_text())['source']!='4ba33fde81cd6117fddad5028a2ba9fac21d1990':raise SystemExit('source')
print('Recorded fixture link refusal, no guest result.')
