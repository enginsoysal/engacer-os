from pathlib import Path
import struct,hashlib,json,re,copy
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
def num(x):return f'0x{x:016x}'
seed=(w/'challenge.bin').read_bytes()
stamp=read('native.json')
need(stamp['source']=='83bdec1e73aaf6e816b14830d51ee935f35dacd7','source')
need(len(seed)==7376,'challenge length')
a,b,c,d,forbidden=struct.unpack_from('<5Q',seed)
need(len({a,b,c,d,forbidden})==5,'distinct times')
full=(a,b,c)
partial=(a,d,c)
docs='/Users/Owner/Documents/'
target=docs+re.search(r'"(TimeQA-[0-9a-f]{14}\.bin)"',(w/'id.h').read_text())[1]
def present(disk,key,h):
    need(disk['hashes'][key]['sha256']==h,key)
def diskcheck(disk,times):
    present(disk,target,sha(seed[40:]))
    need(bytes.fromhex(disk['hashes'][target]['hex'])==seed[40:],'document bytes')
    found=[]
    for path,info in disk['hashes'].items():
        if info['size']!=552 or 'hex' not in info:continue
        raw=bytes.fromhex(info['hex'])
        if raw[:8]!=b'M14ENFM1' or target.encode() not in raw:continue
        need(sha(raw)==info['sha256'],'metadata digest')
        magic,user,filename,x,y,z,attrs,reserved=struct.unpack('<Q256s256sQQQII',raw)
        need(user.split(b'\0')[0]==b'/Users/Owner','record user')
        need(filename.split(b'\0')[0]==target.encode() and reserved==0,'record target')
        need((x,y,z)==times,'persisted timestamps '+repr((x,y,z))+' wanted '+repr(times))
        found.append((path,info['sha256'],attrs))
    need(len(found)==1,'unique V6 record')
    return found[0]
def decode(blob,bits,cold):
    need(len(blob)==8152,'report length')
    pid,width,existing,count=struct.unpack_from('<4I',blob)
    need(pid and width==bits and existing==int(cold),'report identity')
    untouched=0x5a5a5a5a5a5a5a5a
    skip=(untouched,)*3
    ok=(skip,1,0)
    bad=(skip,0,6)
    denied=(skip,0,5)
    read_first=(full,1,0)
    read_next=(partial,1,0)
    first=[ok,read_first,read_first,ok,read_next,((a,untouched,c),1,0),bad,bad]
    common=[read_next,denied,read_next,bad,bad,((untouched,d,untouched),1,0),read_next]
    expected=common if cold else first+common
    need(count==len(expected),'call count')
    for i,wanted in enumerate(expected):
        left,x,y,z,right,res,error=struct.unpack_from('<IQQQIII',blob,16+40*i)
        need(left==right==0x5a5a5a5a,'guard')
        observed=((x,y,z),res,error)
        need(observed==wanted,f'{bits}-bit cold={cold} row {i+1} {observed} vs {wanted}')
    need(not any(blob[16+40*count:816]),'unused slots')
    need(blob[816:]==seed[40:],'actual bytes read by guest')
    return pid
def inspect(bits):
    key='time'+str(bits)
    obs=read(key+'/observation.json')
    meta=read(key+'/fixtures.json')
    hdr=(w/key/'headers.log').read_text()
    need(('IMAGE_FILE_MACHINE_I386' if bits==32 else 'IMAGE_FILE_MACHINE_AMD64') in hdr,'machine')
    need(re.findall('Name: (.*[.]dll)',hdr)==['KERNEL32.dll'],'libraries')
    need(set('SetFileTime GetFileTime'.split())<=set(re.findall(r'Symbol: (\w+)',hdr)),'imports')
    need(stamp['build']==obs['build'],'build')
    need(obs['proof']['source_sha256']==obs['proof']['clone_sha256']==read('base.json')['disk'],'clean clone')
    need(stamp['runtime']==obs['runtime'] and len(stamp['runtime'])==3,'runtime count')
    app=meta['timeprobe']
    need(app['arch']==('Intel;1033' if bits==32 else 'x64;1033'),'MSI platform')
    root='/Applications/Windows/'+app['product']+'/'
    present(obs['before'],'/Users/Owner/Downloads/timeprobe.msi',app['sha256'])
    need(seed==(w/key/'inputs/challenge.bin').read_bytes() and sha(seed)==meta['challenge'],'same file')
    for disk in (obs['before'],obs['boot1-begin'],obs['install-timeprobe']['disk']):
        for name in (target,docs+'report.bin',docs+'cold.bin'):
            need(name not in disk['files'],'prior file')
    for phase in ('review-timeprobe','install-timeprobe','run','reopened','live'):
        need('1117' not in obs[phase]['worker']+obs[phase].get('app',{}).get('notice',''),'1117')
    live=obs['live']
    need('full-closed' in live['worker'] and 'M142_ROOT_EXIT' not in live['log'] and 'M8_CPL3_CREATED' in live['log'],'first observed close')
    need(docs+'report.bin' not in live['disk']['files'],'prior completion')
    initial=diskcheck(live['disk'],full)
    last=None
    for disk in [obs['run']['disk'],obs['boot1-end'],obs['boot2-begin'],obs['reopened']['disk'],obs['boot2-end']]:
        present(disk,docs+'challenge.bin',sha(seed))
        for path,h in stamp['runtime'].items():present(disk,path,h)
        present(disk,root+'timeprobe.exe',app['files']['timeprobe.exe'])
        need(root+'product.bin' in disk['files'],'receipt')
        now=diskcheck(disk,partial)
        if last is None:last=now
        need(last==now,'metadata drift after partial')
    need(initial[0]==last[0] and initial[1]!=last[1] and initial[2]==last[2],'sidecar transition')
    need(docs+'cold.bin' not in obs['boot2-begin']['files'],'prewritten cold report')
    outputs=[]
    for boot in [1,2]:
        log=(w/key/f'boot{boot}.log').read_text()
        need(log.count('M7_DESKTOP_READY build='+obs['build'])==1,'fresh boot')
        need(not re.search(r'KERNEL_PANIC|QUARANTIN|(?:code|error|status|errno)\W*(?:0x0*45d|1117)\b|ERROR_IO_DEVICE|\b1117\b|M8_PROCESS_FAULT',log,re.I),'guest health')
        name='report.bin' if boot==1 else 'cold.bin'
        phase='run' if boot==1 else 'reopened'
        blob=(w/key/name).read_bytes()
        for disk in (obs[phase]['disk'],obs[f'boot{boot}-end'],obs['boot2-end']):
            present(disk,docs+name,sha(blob))
            need(bytes.fromhex(disk['hashes'][docs+name]['hex'])==blob,'raw bytes')
        outputs.append(blob[8:])
        pid=num(decode(blob,bits,boot==2))
        if bits==32:need('PE32_APP path='+root+'timeprobe.exe pid='+pid in log,'x86 start')
        else:need('PE source path: '+root+'timeprobe.exe' in obs[phase]['worker'],'x64 source')
        need('W8_TASK pid='+pid+' owner='+app['product']+' generation='+num(1) in log,'process ownership')
        need('M142_ROOT_EXIT pid='+pid+' code='+num(0) in log,'guest exit')
        for offset in (8,16,20,36,48,92,816,len(blob)-1):
            changed=bytearray(blob)
            changed[offset]^=1
            try:decode(changed,bits,boot==2)
            except ValueError:pass
            else:raise ValueError('mutation undetected '+str(offset))
    try:diskcheck(obs['boot2-end'],full)
    except ValueError:pass
    else:raise ValueError('stale full state accepted')
    print(key,'22 records verified over two boots, 16 mutations and stale state rejected',last[0])
    return outputs
if __name__=='__main__':
    print(target,'full',full,'partial',partial,'denied write',forbidden)
    need(inspect(32)==inspect(64),'architecture differences')
    print('Same results after pid and pointer width. No observed 1117.')

