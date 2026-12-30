from pathlib import Path
import json,re
w=Path(__file__).parent
stamp=json.loads((w/'native.json').read_bytes())
for k in ('anc32','anc64'):
    log=(w/k/'boot1.log').read_text()
    if 'ENGINE_OS_KERNEL_ENTRY build='+stamp['build'] not in log:raise ValueError('build')
    tail=log.split('M125_LOCATION native /Users/Owner/Downloads')[-1]
    if tail.count('M11_SELECTION row=')!=2 or 'M8_CPL3_CREATED' in tail:raise ValueError('expected two selections and no launch')
    if '1117' in log or 'ERROR_IO_DEVICE' in log or 'M8_PROCESS_FAULT' in log:raise ValueError('unexpected error')
    x=json.loads((w/k/'observation.json').read_bytes())
    if any(n in x for n in ('review-ancqa','install-ancqa')):raise ValueError('unexpected launch')
    print(k,'no review or app entry after selections, rejected')
