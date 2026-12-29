from pathlib import Path
import json,re,ast,hashlib
from PIL import Image,ImageChops
w=Path(__file__).parent
stamp=json.loads((w/'native.json').read_bytes())
if not __debug__:raise ValueError('run without optimization')
assert stamp['source']=='642f47c36bedcc43bae7a2682439b317c3ba50f3'
for arch in ('sys32','sys64'):
    d=w/arch
    boot=(d/'boot1.log').read_text()
    assert 'ENGINE_OS_KERNEL_ENTRY build='+stamp['build'] in boot
    assert not re.search(r'M8_JOB_FAILED|M8_PROCESS_FAULT|KERNEL_PANIC|QUARANTIN|0x0*45d\b|ERROR_IO_DEVICE|\b1117\b',boot,re.I)
    lines=(d/'qmp.txt').read_text().splitlines()
    found=[ast.literal_eval('('+s[6:].replace('} {','}, {')+')') for s in lines if s.startswith('focus ')]
    modal=found[0][0]
    start=next(s for m,s in found if m==modal and s['second_title']=='Two')
    final=next(s for m,s in found if m==modal and s['second_title']=='Second updated' and s['foreign_focus144']==[s['second_handle']])
    for s in (start,final):
        assert s['ui_focus144'][0]==s['ui_capture144'][0]==s['ui_capture_owner144'][0]==modal['handle']
        assert s['ui_foreground_pending148']==[0]
    assert start['foreign_focus144']==start['ui_foreground148']==[modal['parent']]
    assert final['foreign_focus144']==final['ui_foreground148']==[final['second_handle']]
    assert start['second_handle']==final['second_handle']!=modal['parent']
    if arch=='sys32':
        event=ast.literal_eval(next(row[8:] for row in lines if row.startswith('run key ')))
        assert event['key']=='end' and event['reply']=={} and event['state']==final
    assert lines[-1].startswith('TypeError: slice indices')
    img=Image.open((d/('run-qmp-%03d.png'%event['before'])) if arch=='sys32' else (d/'failure.png')).convert('RGB')
    rect=(592,110,800,145)
    assert any(ImageChops.difference(Image.open(f).convert('RGB').crop(rect),img.crop(rect)).getbbox() and ImageChops.difference(Image.open(f).convert('RGB').crop((165,167,465,339)),img.crop((165,167,465,339))).getbbox() is None for f in d.glob('run-qmp*.png'))
    print(arch,'REJECTED before host recorder exception: changed title and root focus',modal['parent'],'to',final['second_handle'],'with popup still focused and captured',modal['handle'],'No 1117 indication; no completed report.')

