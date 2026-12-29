"""Replay a rejected build, retaining verify.py as the strict acceptance gate."""
from pathlib import Path
import runpy,subprocess,sys
import pixels
from PIL import Image
w=Path(__file__).parent
acceptance=w/'verify.py'
original=subprocess.run([sys.executable,'-B',acceptance],capture_output=True,text=True)
if not original.returncode or 'no valid visible text / check / uncheck sequence in kid64 run' not in original.stderr:raise ValueError('did not reproduce original rejection')
strict=pixels.validate
rejected=[]
def expect_rejection(folder,tag,sequence):
    if folder.name=='kid32':return strict(folder,tag,sequence)
    try:strict(folder,tag,sequence)
    except ValueError as exc:
        if 'no valid visible text / check / uncheck sequence' not in str(exc):raise
    else:raise ValueError('unexpected successful x64 frame')
    colors=[]
    for rec in sequence:
        with Image.open(folder/rec['name']) as src:
            frame=src.convert('RGB').crop((142,135,540,374))
            title=frame.crop((24,35,324,71));button=frame.crop((24,108,264,148))
            colors.append((len(title.getcolors(65536)),len(button.getcolors(65536))))
    if (1,1) not in colors or not any(a==1 and b>10 for a,b in colors):raise ValueError('did not reproduce blank control')
    rejected.append(tag)
    print('REJECTED',tag,'STATIC/BUTTON distinct colors',colors)
pixels.validate=expect_rejection
try:runpy.run_path(str(acceptance))
finally:pixels.validate=strict
if rejected!=['run','fresh']:raise ValueError(rejected)
print('BUILD REJECTED. x64 reports alone do not prove child drawing.')

