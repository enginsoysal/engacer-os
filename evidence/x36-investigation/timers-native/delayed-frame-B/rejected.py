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
records=json.loads((folder/'observation.json').read_bytes())['fresh']['frames']
def crop(index):
    row=records[index]
    with Image.open(folder/row['name']) as im:
        return im.convert('RGB').crop((280,140,782,405))
if [bool(records[n]['modal']) for n in (1,2,3,4,5,6,7)]!=[True,False,False,True,False,True,False]:raise ValueError('frame order')
if crop(1).tobytes()!=crop(2).tobytes():raise ValueError('initial lag not seen')
if not crop(3).tobytes()==crop(5).tobytes()==crop(7).tobytes():raise ValueError('background disagreement')
if sum(any(c) for c in ImageChops.difference(crop(2),crop(3)).getdata())!=132112:raise ValueError('unexpected repaint')
print('Frame 2 still shows the modeless dialog. Frame 3 matches the uncovered background in both frames 5 and 7 exactly.')
import diagnostics
sys.modules['pixels']=diagnostics
runpy.run_path(str(w/'verify.py'))
print('Diagnostic analysis only. The original immediate repaint criterion FAILED.')

