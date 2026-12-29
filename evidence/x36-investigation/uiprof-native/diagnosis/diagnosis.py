from pathlib import Path
from PIL import Image
import json,re,hashlib,copy
root=Path(__file__).parent
def need(test):
    if not test:raise ValueError('diagnostic mismatch')
def read(p):return json.loads(p.read_bytes())
def review(raw,snap,product):
    calls=[r for r in raw if r.get('api')=='CreateDirectoryW']
    need(len(calls)==6 and [r['last'] for r in calls[:-1]]==[183,5,5,183,183])
    need(all(r['result']==0 for r in calls[:-1]))
    for r in calls[:-1]:
        nxt=raw[raw.index(r)+1]
        need(nxt['api']=='GetLastError' and nxt['result']==r['last'])
    row=calls[-1]
    need(row['result']==1 and row['last']==183)
    base='C:\\Users\\Owner\\AppData\\Temp\\'
    need(row['path'].startswith(base) and re.fullmatch('ns[a-z]0002[.]TMP',row['path'][len(base):]))
    leaf=row['path'].split('\\')[-1]
    private='/Applications/Windows/'+product+'/.Engacer/Temp/'+hashlib.sha256(b'/Users/Owner').hexdigest()[:32]+'/'+leaf
    need(private in snap['files'] and private not in snap['hashes'])
    need('/Users/Owner/AppData/Temp/'+leaf not in snap['files'])
    msg=raw[raw.index(row)+1]
    need(msg['api']=='MessageBoxIndirectW' and msg['size']==40 and msg['style']=='0x10' and msg['title']==' Setup')
    need(msg['text']=="Error! Can't initialize plug-ins directory. Please try again later.")
    need('T02' in raw[-1]['debug_error'])
for name in ['uipfirefox','uipthunderbird']:
    d=root/name
    raw=read(d/'observed.json')
    snap=read(d/'observation.json')['run']['disk']
    prod=read(d/'fixtures.json')['uipqa']['product']
    review(raw,snap,prod)
    for mode in ('path','message','result','volume'):
        a,b=copy.deepcopy((raw,snap))
        if mode=='path':a[-3]['path']='other'
        if mode=='message':a[-2]['text']='ok'
        if mode=='result':a[-3]['result']=0
        if mode=='volume':b['files']=[]
        try:review(a,b,prod)
        except ValueError:pass
        else:raise ValueError('accepted '+mode)
    frameinfo=read(d/'run-frames.json')
    need(len(frameinfo)>0)
    for digest in set(h for t,h in frameinfo):
        with Image.open(d/('run-'+digest+'.png')) as im:
            hdr=f'P6\n{im.width} {im.height}\n255\n'.encode()
            need(hashlib.sha256(hdr+im.convert('RGB').tobytes()).hexdigest()==digest)
    print(name,'first child only:',raw[-3]['path'],'created, API message observed. Four mutations rejected.',len(frameinfo),'QMP captures.')

