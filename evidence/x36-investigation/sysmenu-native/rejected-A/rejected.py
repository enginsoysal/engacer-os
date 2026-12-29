from pathlib import Path
import json,re,hashlib
from PIL import Image,ImageChops
w=Path(__file__).parent
stamp=json.loads((w/'native.json').read_bytes())
if not __debug__:raise ValueError('run without optimization')
assert stamp['source']=='b29ae08af6a341f9d29f20be0672db937c481d2b'
for arch in ('sys32','sys64'):
    folder=w/arch
    boot=(folder/'boot1.log').read_text()
    assert 'ENGINE_OS_KERNEL_ENTRY build='+stamp['build'] in boot
    assert not re.search(r'M8_JOB_FAILED|M8_PROCESS_FAULT|KERNEL_PANIC|QUARANTIN|0x0*45d\b|ERROR_IO_DEVICE|\b1117\b',boot,re.I)
    lines=(folder/'qmp.txt').read_text().splitlines()
    assert lines[0].startswith("run visible popup {'handle': ") and "'area': [22, 20, 300, 172]" in lines[0]
    assert lines[1:3]==["run key {'key': 'end', 'before': 5, 'reply': {}}","run key {'key': 'ret', 'before': 5, 'reply': {}}"]
    assert 'TimeoutError' in lines[-1]
    obs=json.loads((folder/'observation.json').read_bytes())
    assert 'run' not in obs
    assert '/Users/Owner/Documents/report.bin' not in obs['boot1-end']['files']
    assert len(list(folder.glob('run-qmp-*.png')))==9
    frame=Image.open(folder/'run-qmp-005.png').convert('RGB')
    end=Image.open(folder/'failure.png').convert('RGB')
    box=(165,167,465,339)
    assert ImageChops.difference(frame.crop(box),end.crop(box)).getbbox() is None
    for extra in range(6,9):
        assert ImageChops.difference(Image.open(folder/('run-qmp-%03d.png'%extra)).convert('RGB').crop(box),end.crop(box)).getbbox() is None
    assert frame.getpixel((382,181))==frame.getpixel((382,325))
    assert len(json.loads((folder/'cpu.json').read_bytes())['records'])>1
    print(arch,'REJECTED. End and Enter acknowledged but no selected Close row and popup remained open. No completed report and no 1117 indication.')

