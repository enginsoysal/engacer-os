from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['source']=='8752f9905dc30c3561dc1016c93273d9a6d06637','source')
challenge=(w/'challenge.bin').read_bytes()

need(len(challenge)==128,'challenge')
def one(bits,raw,fresh):
    need(len(raw)==640,'size')
    h=struct.unpack_from('<160I',raw)
    pid=h[1]
    need(pid and h[:8]==(bits,pid,1,1,0,fresh,0,127) and h[56]==1,'headers '+str(h[:12]))
    need(raw[64:192]==challenge,'challenge')
    need(h[8:11]==(0,2,0),'missing test child '+str(h[8:11]))
    need(h[11:13]==(1,0) and h[13] and h[14] and h[13]!=pid,'actual child')
    need(h[48:53] in [(0,1,2,1,1),(258,1,259,1,1)],'timeout with still-active status or signalled process with exit 2')
    return pid
from timeline import timeline
import copy
from PIL import Image
def observation(key,raw,log,target):
    need('T02' in raw[-1]['debug_error'],'documented QMP stop')
    need(not any('issue' in r for r in raw),'unreadable arguments')
    msg=[r for r in raw if r.get('api')=='MessageBoxIndirectW']
    need(len(msg)==1 and msg[0]['title']==' Setup' and msg[0]['style']=='0x11' and msg[0]['size']==40,'dialog')
    if key=='ancthunderbird':need("requires Microsoft Windows 10 x64 or newer" in msg[0]['text'],'version text')
    else:need(msg[0]['text']=='','empty message on Firefox')
    maps=re.findall('PE32_DLL_MAP path='+re.escape(target+'/.Engacer/Temp/'+sha(b'/Users/Owner')[:32]+'/')+r'(ns[a-z]0002\.TMP)/System\.dll base=0x([a-f0-9]+)',log)
    need(len(maps)==9 and len(set(maps))==1,'narrow map evidence')
    need(log.count('PE32_DLL_UNMAP base=0x'+maps[0][1])==9,'unmaps')
    if kind=='ancestor':
        dirs=[r for r in raw if r.get('api')=='CreateDirectoryW']
        need(len(dirs)==6 and [r['result'] for r in dirs]==[0]*5+[1],'creation results')
        need(dirs[-1]['path']=='C:\\Users\\Owner\\AppData\\Temp\\'+maps[0][0],'plugin directory')
        for path in ['C:\\Users','C:\\Users\\Owner']:
            r=next(r for r in dirs if r['path']==path)
            need(r['last']==183,'already exists')
            need(any(v.get('path')==path and v.get('api')=='GetFileAttributesW' and v['result']==16 for v in raw),'directory bit')
    else:loader(raw)
def validate(key):
    d=w/key
    x=read(key+'/observation.json')
    fixtures=read(key+'/fixtures.json')
    case=fixtures['ancqa']
    ref=read('reference.json')['seal'+key[3:]]
    sup=read(key+'/supply.json')
    need(sup['msi']==ref['msi'] and sup['wrapped']==ref['stream'],'supplier input')
    need(sup['setup']==case['files']['setup.exe'],'child PE')
    target='/Applications/Windows/'+case['product']
    log=(d/'boot1.log').read_text()
    need(x['build']==stamp['build'] and 'ENGINE_OS_KERNEL_ENTRY build='+stamp['build'] in log,'build')
    need(x['runtime']==stamp['runtime'] and len(x['runtime'])==3,'runtime')
    need(x['proof']['source_sha256']==x['proof']['clone_sha256']==read('base.json')['disk'],'clone')
    need(not re.search(r'M8_JOB_FAILED|M8_PROCESS_FAULT|KERNEL_PANIC|QUARANTIN|0x0*45d\b|ERROR_IO_DEVICE|\b1117\b',log,re.I),'guest health')
    errs=x['run']['worker']+x['run']['app']['notice']
    need('1117' not in errs,'worker')
    h=x['run']['disk']['hashes']
    need(h[target+'/setup.exe']['sha256']==sup['setup'],'setup on disk')
    blob=(d/'report.bin').read_bytes()
    need(bytes.fromhex(h['/Users/Owner/Documents/report.bin']['hex'])==blob,'report on disk')
    pid=one(32,blob,0)
    child=struct.unpack_from('<I',blob,52)[0]
    need(f'W8_PROCESS_CREATE parent=0x{pid:016x} child=0x{child:016x} machine=i386' in log,'child')
    need(f'M142_CHILD_EXIT pid=0x{child:016x} code=0x0000000000000002' in log,'exit 2')
    rows=timeline(d)
    need(rows[1][2][-1]=='ExitProcess' and 'MessageBoxIndirectW' in rows[1][2],'observed child')
    raw=read(key+'/observed.json')
    observation(key,raw,log,target)
    for mode in ('style','message','hidden','unmapped'):
        altered=copy.deepcopy(raw)
        dlg=next(v for v in altered if v.get('api')=='MessageBoxIndirectW')
        if mode=='style':dlg['style']='0x10'
        if mode=='message':dlg['text']='unverified'
        if mode=='hidden':altered.remove(dlg)
        try:observation(key,altered,log.replace('PE32_DLL_MAP path=','missing',1) if mode=='unmapped' else log,target)
        except ValueError:pass
        else:raise ValueError('accepted '+mode)
    frameinfo=read(key+'/run-frames.json')
    need(len(frameinfo)>0,'captures')
    for digest in set(h for t,h in frameinfo):
        with Image.open(d/('run-'+digest+'.png')) as im:
            hdr=f'P6\n{im.width} {im.height}\n255\n'.encode()
            need(hashlib.sha256(hdr+im.convert('RGB').tobytes()).hexdigest()==digest,'raw QMP pixels')
    print(key,'one child, nine maps, exit 2, four mutations rejected, no 1117,',len(frameinfo),'QMP captures')
kind='loader'
def loader(raw):
    def check(rows):
        events=[r for r in rows if r.get('space')==1]
        version=[r for r in events if r['api'].startswith(('GetVersion','GetSystemInfo','GetNativeSystemInfo'))]
        need(len(version)==1 and version[0]['api']=='GetVersion' and version[0]['result']==0x1db10106,'guest version sample')
        attempts=[r for r in events if r['api']=='LoadLibraryExW' and r['path'].endswith('\\System.dll')]
        need(len(attempts)==9 and all(r['flags']=='0x8' and r['result']==0 and r['last']==126 for r in attempts),'actual private DLL return and error')
        imports=[(r['module'],r['name'],r['result']) for r in events if r['api']=='GetProcAddress']
        need(imports==[('0x40010000','SetDefaultDllDirectories',1073744688),('0x40010000','GetUserDefaultUILanguage',1073745760),('0x40060000','680',1073745776)],'three builtin lookups only')
    check(raw)
    for api,k,v in [('GetProcAddress','result',0),('GetVersion','result',10),('LoadLibraryExW','result',0x50000000),('LoadLibraryExW','last',0)]:
        altered=copy.deepcopy(raw)
        next(r for r in altered if r.get('space')==1 and r['api']==api and (api!='LoadLibraryExW' or r['path'].endswith('\\System.dll')))[k]=v
        try:check(altered)
        except ValueError:pass
        else:raise ValueError('accepted false loader result')
    print('GetVersion 0x1db10106. Nine System.dll calls returned NULL/126. Four loader mutations rejected.')
def report_imports():
    for key in ('ancfirefox','ancthunderbird'):
        d=w/key
        report=(d/'system-imports.log').read_text()
        x=read(key+'/observation.json')
        path=report.splitlines()[0].split(': ',1)[1]
        row=x['run']['disk']['hashes'][path]
        digest='b711c4f17690421c9dc8ddb9ed5a9ddc539b3a28f11e19c851e25dcfc7701c04'
        need('hex' not in row and row['sha256']==digest and row['size']==22976 and ('SHA-256: '+digest) in report,'private DLL digest, no bytes')
        need('Format: COFF-i386' in report and 'llvm-readobj --coff-imports System.dll' in report,'import metadata')
        need('Name: ole32.dll' in report and 'Symbol: StringFromGUID2' in report and 'Symbol: CLSIDFromString' in report and 'Symbol: wsprintfW' in report,'observed imports')
        names=set(x['api_map']['names'])|{r[0] for r in x['api_map']['kernel_slots']}
        need('wsprintfW' in names and 'StringFromGUID2' not in names and 'CLSIDFromString' not in names,'observed i386 maps')
        def check_dict(a):
            if isinstance(a,list):
                for v in a:check_dict(v)
            if isinstance(a,dict):
                for k,v in a.items():
                    if k.lower().endswith('.dll') and isinstance(v,dict):need('hex' not in v,'included DLL bytes')
                    check_dict(v)
        check_dict(x)
report_imports()


for k in ('ancfirefox','ancthunderbird'):validate(k)
