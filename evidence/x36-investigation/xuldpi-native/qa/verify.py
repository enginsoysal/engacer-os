from PIL import Image,ImageChops
from pathlib import Path
import hashlib
def measure(im):
    width,height=im.size
    bottom_color=im.getpixel((width-1,height-1))
    top=height
    for y in range(height-1,height//2,-1):
        row=im.crop((0,y,width,y+1))
        count=sum(n for n,v in row.getcolors(width) if v==bottom_color)
        if count*2<=width:break
        top=y
    if not height//2<top<height-4:raise ValueError('no taskbar boundary '+str((width,height,top,bottom_color)))
    if im.crop((0,top,width,top+1)).getcolors(1)!=[(width,bottom_color)]:raise ValueError('uneven taskbar top')
    return width,height,top
from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='f5fa5e54cf2d7a8896bcefa91b8a91a1656c224d687c9616fe8a50a7dfe9457a','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 expected={'shcore-scaling':'GetDpiForMonitor GetScaleFactorForMonitor'}
 for dll,names in expected.items():
    block=re.search(r'Name: api-ms-win-'+dll+r'-l1-1-1.dll\n([^}]+)',text)
    need(block and sorted(re.findall('Symbol: ([^ ]+) ',block[1]))==sorted(names.split()),'static imports '+dll)
 need(native['source']=='de4a0c372c0ade6aedcb94134927ceddca030736' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
 need(x['runtime']==native['runtime'] and x['proof']['source_sha256']==x['proof']['clone_sha256']==read('base.json')['disk'],'baseline')
 need(not re.search(r'M8_PROCESS_FAULT|KERNEL_PANIC|QUARANTIN|0x0*45d\b|ERROR_IO_DEVICE|\b1117\b|M8_JOB_FAILED',log,re.I),'guest health')
 need(len(cpu)>=1 and all(row['cpl']==3 and row['ip']=='0x140001000' and 'DPL=3 CS64' in row['cs'] for row in cpu),'guest-mode entry')
 root='/Applications/Windows/'+case['product']+'/'
 need(x['before']['hashes']['/Users/Owner/Downloads/vriqa.msi']['sha256']==case['sha256'],'MSI')
 need(docs+'report.bin' not in x['before']['files'],'prior report')
 for disk in (x['install-vriqa']['disk'],x['boot1-end']):
    need(root+'product.bin' in disk['hashes'],'registration')
    for f,digest in case['files'].items():need(disk['hashes'][root+f]['sha256']==digest,'changed fixture')
 run=x['run']
 need('PE source path: '+root+'vriqa.exe' in run['worker'] and 'M142_ROOT_EXIT pid=0x000000000000000a code=0x0000000000000000' in log[run['start']:run['end']],'execution')
 need(sha(seed)==read('vri64/fixtures.json')['challenge'] and list(map(int,(w/'seed.h').read_text().split(',')))==list(seed),'seed')
 need(docs+'restart.bin' not in x['before']['files'],'prior data file')
 def payload(name):
    p=docs+name+'.bin'
    obj=run['disk']['hashes'][p]
    raw=bytes.fromhex(obj['hex'])
    need(obj==x['boot1-end']['hashes'][p] and sha(raw)==obj['sha256'] and len(raw)==obj['size'],'disk integrity')
    return raw
 raw=payload('report')
 words=list(struct.unpack('<96I',raw))
 oracle=read('expected.json')
 need(len(oracle)==87,'reference count')
 targets=oracle+[0]*(95-len(oracle))+[len(oracle)]
 errors=[(i,hex(j),hex(k)) for i,(j,k) in enumerate(zip(words,targets)) if j!=k]
 need(not errors,repr(errors))
 need('M73_SCALE_APPLIED choice=0x0000000000000002 actual=0x0000000000000002' in log,'native scale setting')
 need(words[24:26]==words[19:21] and words[29]==100,'effective DPI and scale')
 need(len(run['frames'])>=1,'real frames')
 for frame in run['frames']:
    img=(w/'vri64'/frame['name']).read_bytes()
    need(sha(img)==frame['sha256'] and img[:8]==b'\x89PNG\r\n\x1a\n','QMP frame')
    actual=struct.unpack('>II',img[16:24])
    need(all(x*100==y*words[29] for x,y in zip(actual,words[:2])),'physical vs logical scale')
from PIL import Image
for frame in x['run']['frames']:
    width,height,bottom=measure(Image.open(w/'vri64'/frame['name']).convert('RGB'))
    need((width,height,bottom)==(1280,800,740),'screen and work area')
validate(x,log,cpu)
for i in range(101):
 q=copy.deepcopy(x);t=log;f=cpu
 if i<96:
    path=docs+'report.bin'
    obj=q['run']['disk']['hashes'][path]
    raw=bytearray.fromhex(obj['hex'])
    raw[i*4]^=1
    obj['hex']=raw.hex();obj['sha256']=sha(raw)
    q['boot1-end']['hashes'][path]=obj
 elif i==96:q['runtime']={}
 elif i==97:t+=' ERROR_IO_DEVICE 1117'
 elif i==98:f=[]
 elif i==99:t=t.replace('M73_SCALE_APPLIED','BROKEN')
 else:q['run']['frames'][0]['sha256']=''
 try:validate(q,t,f)
 except ValueError:continue
 raise ValueError(f'accepted mutation {i}')
print('87 fields, logical DPI and scale independently measured. 101 mutations rejected. No marker for 1117.')

import subprocess,sys
run=subprocess.run([sys.executable,'-B',w/'original-verify.py'],capture_output=True)
need(run.returncode!=0 and b"ValueError: [(72, '0x64', '0xbdea0fe1'), (76, '0x64', '0xbdea0fe1')]" in run.stderr,'historical rejection')
need(read('hostscale.json')==[[0,0,100],[1,0,100],[57005,0,100]],'Windows observation')
