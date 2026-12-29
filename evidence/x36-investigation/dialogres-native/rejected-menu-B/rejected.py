from pathlib import Path
import json,re,hashlib
from PIL import Image,ImageChops
w=Path(__file__).parent
stamp=json.loads((w/'native.json').read_bytes())
if not __debug__:raise ValueError('run without optimization')
assert stamp['source']=='642f47c36bedcc43bae7a2682439b317c3ba50f3'
exec((w/'verify.py').read_text(encoding='utf-8-sig').split("for k in ['sys32','sys64']:")[0])
validate('sys32')
folder=w/'sys64'
boot=(folder/'boot1.log').read_text()
assert 'ENGINE_OS_KERNEL_ENTRY build='+stamp['build'] in boot
health=r'M8_JOB_FAILED|M8_PROCESS_FAULT|KERNEL_PANIC|QUARANTIN|0x0*45d\b|ERROR_IO_DEVICE|\b1117\b'
assert not re.search(health,boot,re.I)
lines=(folder/'qmp.txt').read_text().splitlines()
assert lines[0].startswith("run visible popup {'handle': ") and "'area': [22, 20, 300, 172]" in lines[0]
assert lines[1:3]==["run key {'key': 'end', 'before': 7, 'reply': {}}","run key {'key': 'ret', 'before': 7, 'reply': {}}"]
assert 'TimeoutError' in lines[-1]
obs=json.loads((folder/'observation.json').read_bytes())
assert 'run' not in obs
assert '/Users/Owner/Documents/report.bin' not in obs['boot1-end']['files']
for action in ['review-sysqa','install-sysqa']:
    assert not re.search(health,obs[action]['worker']+obs[action]['app']['notice'],re.I)
frames=sorted(folder.glob('run-qmp-*.png'))
assert len(frames)>=8
frame=Image.open(frames[7]).convert('RGB')
end=Image.open(folder/'failure.png').convert('RGB')
box=(165,167,465,339)
for extra in frames[7:]:
    assert ImageChops.difference(Image.open(extra).convert('RGB').crop(box),end.crop(box)).getbbox() is None
assert frame.getpixel((382,181))==frame.getpixel((382,325))
assert len(json.loads((folder/'cpu.json').read_bytes())['records'])>1
print('AMD64 REJECTED. End and Enter acknowledged but no selected Close row and popup remained open. No completed report. No 1117 indication in logged boot or completed actions. Timed-out user process has no terminal status.')

