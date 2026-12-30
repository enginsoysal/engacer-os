from pathlib import Path
import json,re,hashlib,copy
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
x=read('vri64/observation.json');log=(w/'vri64/boot1.log').read_text()
def test(x,log):
 if x['build']!='607787603d63707c966e89ff2791ac79' or read('native.json')['source']!='9ed09322bb112ed97ac57be7400303e2ef97c32c':raise ValueError('build')
 if x['before']['hashes']['/Users/Owner/Downloads/vriqa.msi']['sha256']!='d6e10074d9d22a2d72eeb9f90436919628f12725a4f450f00c519c8dcdc560f6':raise ValueError('MSI')
 if 'M142_ROOT_EXIT pid=0x000000000000000a code=0x0000000000000049' not in log or 'M8_JOB_FAILED code=0x0000000000000049' not in log:raise ValueError('missing failure')
 if '/Users/Owner/Documents/report.bin' in x['boot1-end']['files'] or re.search(r'M8_PROCESS_FAULT|KERNEL_PANIC|QUARANTIN|0x0*45d\b|ERROR_IO_DEVICE|\b1117\b',log,re.I):raise ValueError('different error')
test(x,log)
for s in (log+' 1117',log.replace('0049','0000')):
 try:test(x,s)
 except ValueError:continue
 raise ValueError('mutation accepted')
print('Test setup stopped at nested key creation with exit 73. No RegGetValueW result measured.')
