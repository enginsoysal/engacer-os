from pathlib import Path
import json
w=Path(__file__).parent
try:import verify
except ValueError as exc:
    if 'missing user-mode entry' not in str(exc) or "'0x40100ea1': 0" not in str(exc):raise
    obj=json.loads((w/'sys32'/'observation.json').read_bytes())['controls']
    if obj['exports'][23:25]!=[0x40100ea1,0x40100f58]:raise ValueError('unexpected exports')
    if 'exports[23:24]' not in (w/'control.py').read_text():raise ValueError('wrong source')
    print('REJECTED instrumentation. Tracing index 23 included unrequested EnableWindow and omitted SetWindowTextW. A fresh capture using index 24 is required.')
else:raise ValueError('expected failed instrumentation')

