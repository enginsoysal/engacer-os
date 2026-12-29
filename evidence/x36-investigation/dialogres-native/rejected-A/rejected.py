from pathlib import Path
import json
w=Path(__file__).parent
try:import verify
except ValueError as exc:
    if 'missing user-mode entry' not in str(exc) or "'0x401022fa': 0" not in str(exc):raise
    obj=json.loads((w/'dlg32'/'observation.json').read_bytes())['controls']
    if obj['exports'][54:58]!=[0x401022fa,0x40102c18,0x40102c42,0x40102c6b]:raise ValueError('unexpected exports')
    if 'exports[54:57]' not in (w/'control.py').read_text():raise ValueError('wrong source')
    print('REJECTED instrumentation. Tracing indices 54 to 56 included unrequested MessageBoxW and omitted GetDlgItem. A fresh capture using 55 to 57 is required.')
else:raise ValueError('expected failed instrumentation')

