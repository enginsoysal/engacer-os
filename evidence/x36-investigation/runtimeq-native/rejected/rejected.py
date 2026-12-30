from pathlib import Path
import json,re,subprocess,sys
w=Path(__file__).parent
x=json.loads((w/'vri64/observation.json').read_bytes())
log=(w/'vri64/boot1.log').read_text()
if not __debug__:raise ValueError('requires assertions')
assert 'BaseRelocationTableRVA: 0x0' in (w/'vri64/myqa.dll.txt').read_text()
assert 'The fixed Windows image base is outside the supported x64 address range.' in x['run']['worker']
assert 'M142_ROOT_EXIT pid=0x000000000000000a code=0x0000000000000001' in log
assert '/Users/Owner/Documents/report.bin' not in x['boot1-end']['files']
assert not re.search(r'M8_PROCESS_FAULT|KERNEL_PANIC|QUARANTIN|0x0*45d\b|ERROR_IO_DEVICE|\b1117\b',log,re.I)
test=subprocess.run([sys.executable,'-B',w/'verify.py'],capture_output=True,text=True)
assert test.returncode and 'ValueError: guest health' in test.stderr,test.stderr
print('Rejected fixed DLL input. Guest application exited 1. No measurement accepted.')
