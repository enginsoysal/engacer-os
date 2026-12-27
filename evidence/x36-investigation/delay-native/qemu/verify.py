from pathlib import Path
import json,re,hashlib,struct
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
def num(x):return f'0x{x:016x}'
def oracle(data,seed,pid,layout,missing):
    need(len(data)==(128 if missing else 640),'report length')
    z=struct.unpack_from('<32I',data)
    need(z[0]==pid and z[1]==(1 if missing else 2) and z[2]==1 and z[3]==1 and z[5]==0,'process, helper, load and free counters')
    order=['checkAbsentExport36'] if missing else ['malloc','free']
    need(set(order)==set(layout['records']),'import set')
    for j,key in enumerate(order):
        desc,slot,before,previous,name,module,result,after=z[8+8*j:16+8*j]
        record=layout['records'][key]
        need((desc,slot,before,name)==(layout['descriptor'],record['slot'],record['thunk'],record['name']),'IAT or thunk mismatch')
        need(module and module==z[13] and previous==(module if j else 0),'module slot')
        if missing:
            need(result==0 and after==127 and z[4]==before,'missing name resolution')
        else:
            need(result and result!=before and result==after,'cache write')
    if missing:
        need(not any(z[16:]),'unexpected positive records')
        return
    need(z[6:8]==(1,2) and z[4]==z[14] and z[14]!=z[22],'cache lifetime or target alias')
    need(all(p and p%8==0 for p in z[24:]),'heap address')
    need(data[128:]==bytes((seed[(i+j)%32]^(43*j+7*i))%256 for j in range(8) for i in range(64)),'allocated content')


def check():
    stamp=read("native.json")
    need(stamp['source']=='f0b0be77d1ffe265d230abc886f19927df2e508b','kernel')
    for key in ('delayok','delaymissing'):
        obs=read(key+'/observation.json')
        meta=read(key+'/fixtures.json')
        seed=(w/key/'inputs/challenge.bin').read_bytes()
        log=(w/key/'boot1.log').read_text()
        hdr=(w/key/'headers.log').read_text()
        need('ImageBase: 0x400000' in hdr and 'IMAGE_FILE_MACHINE_I386' in hdr and 'IMAGE_FILE_RELOCS_STRIPPED' in hdr,'fixed image')
        need(re.findall('Name: (.*[.]dll)',hdr)==['KERNEL32.dll','MSVCRT.dll'],'import libraries')
        static,delayed=hdr.split('DelayImport {')
        need('Name: KERNEL32.dll' in static and 'Name: MSVCRT.dll' in delayed,'descriptor kind')
        need(all('Symbol: '+name+' (0)' in static for name in ['LoadLibraryA','GetProcAddress','GetLastError','FreeLibrary']),'static functions')
        need(len(seed)==32 and sha(seed)==meta['challenge'],'seed')
        need(stamp['build']==obs['build'] and 'M7_DESKTOP_READY build='+obs['build'] in log,'boot')
        need(obs['proof']['source_sha256']==obs['proof']['clone_sha256']==read('base.json')['disk'],'clean clone')
        need(not re.search(r'KERNEL_PANIC|QUARANTIN|(?:code|error|status|errno)\W*(?:0x0*45d|1117)\b|ERROR_IO_DEVICE|\b1117\b|M8_PROCESS_FAULT',log,re.I),'guest health')
        need(stamp['runtime']==obs['runtime'] and len(stamp['runtime'])==3,'runtime count')
        def present(d,key,h):need(d['hashes'][key]['sha256']==h,key)
        for k,h in stamp['runtime'].items():
            present(obs['before'],k,h)
            present(obs['boot1-end'],k,h)
        app=meta['delayprobe']
        root='/Applications/Windows/'+app['product']+'/'
        docs='/Users/Owner/Documents/'
        report=docs+'report.bin'
        present(obs['before'],'/Users/Owner/Downloads/delayprobe.msi',app['sha256'])
        present(obs['before'],docs+'challenge.bin',sha(seed))
        for phase in ('before','boot1-begin'):
            need(root+'delayprobe.exe' not in obs[phase]['files'],'preinstalled')
            need(report not in obs[phase]['files'],'prewritten')
        for phase in ('review-delayprobe','install-delayprobe','run'):
            need('1117' not in obs[phase]['worker']+obs[phase]['app']['notice'],'1117')
        need(report not in obs['install-delayprobe']['disk']['files'],'prior result')
        present(obs['boot1-end'],root+'delayprobe.exe',app['files']['delayprobe.exe'])
        need(root+'product.bin' in obs['boot1-end']['files'],'receipt')
        match=re.search(r'PE32_APP path='+re.escape(root+'delayprobe.exe')+r' pid=(0x[0-9a-f]+)',log)
        need(match,'x86 start')
        pid=match[1]
        need('W8_TASK pid='+pid+' owner='+app['product']+' generation='+num(1) in log,'process ownership')
        want=0 if key=='delayok' else 127
        need('M142_ROOT_EXIT pid='+pid+' code='+num(want) in log,'guest exit')
        data=(w/key/'report.bin').read_bytes()
        present(obs['boot1-end'],report,sha(data))
        need(bytes.fromhex(obs['boot1-end']['hashes'][report]['hex'])==data,'raw report')
        layout=read(key+'/layout.json')
        need(layout['exe']==app['files']['delayprobe.exe'],'rebuilt EXE')
        oracle(data,seed,int(pid,16),layout,want!=0)
        z=struct.unpack_from('<32I',data)
        print(key,app['product'],'pid',pid,'helper invocations',z[1],'loads',z[2],'released',z[3],'targets',hex(z[14]),hex(z[22]),'exit',want)
        for offset in ([16,60] if want else [4,40,56,88,612]):
            modified=bytearray(data)
            modified[offset]^=1
            try:oracle(modified,seed,int(pid,16),layout,want!=0)
            except ValueError as exc:print('rejected altered byte',offset,str(exc))
            else:raise ValueError('accepted altered result')
    print('No 1117 signature in either recorded boot or Windows job output.')
if __name__=='__main__':check()


