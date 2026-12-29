from pathlib import Path
import json,sys,runpy
from PIL import Image,ImageChops
w=Path(__file__).parent
try:runpy.run_path(str(w/'verify.py'))
except ValueError as exc:
    if str(exc)!='did not close':raise
    print('REJECTED by strict first-absent-frame check.')
else:raise ValueError('rejection not reproduced')
folder=w/'dlg32'
records=json.loads((folder/'observation.json').read_bytes())['run']['frames']
def crop(index):
    row=records[index]
    with Image.open(folder/row['name']) as im:
        return im.convert('RGB').crop((280,140,782,405))
if [bool(records[n]['modal']) for n in (2,3,4,5,6,7,8)]!=[True,False,False,True,False,True,False]:raise ValueError('frame order')
if crop(2).tobytes()!=crop(3).tobytes():raise ValueError('initial lag not seen')
if not crop(4).tobytes()==crop(6).tobytes()==crop(8).tobytes():raise ValueError('background disagreement')
if sum(any(c) for c in ImageChops.difference(crop(3),crop(4)).getdata())!=132112:raise ValueError('unexpected repaint')
print('Frame 3 still shows the modeless dialog. Frame 4 matches the uncovered background in both frames 6 and 8 exactly.')
import diagnostics
sys.modules['pixels']=diagnostics
runpy.run_path(str(w/'verify.py'))
print('Diagnostic analysis only. The original immediate repaint criterion FAILED.')

