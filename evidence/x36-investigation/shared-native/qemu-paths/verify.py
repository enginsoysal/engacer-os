from pathlib import Path
import struct,hashlib,json,re
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
def num(x):return f'0x{x:016x}'
marker=0x4ab251ed
seed=(w/'challenge.bin').read_bytes()
stamp=read('native.json')
need(stamp['source']=='84a1cf78fc6ef66c7f903f6f0919cc24763688d8','kernel source')
need(len(seed)==1024 and seed[:512]!=seed[512:],'challenge')
dirname=re.search(r'"(PathQA-[0-9a-f]{14})"',(w/'id.h').read_text())[1]
folder='/Users/Owner/Documents/'+dirname
def records(bits):
    def ok(ret=1,value=marker):return ret,0,value
    def err(code):return 0,code,marker
    missing=(0xffffffff,2,marker)
    return [
        ok(),ok(1,259),err(998 if bits==32 else 87),err(6),missing,
        ok(),err(183),ok(16),ok(),err(5),
        err(145),ok(32),ok(),ok(1),err(5),
        ok(),ok(),missing,ok(2),err(183),
        err(183),ok(),missing,ok(2),ok(),
        err(3),ok(),err(5),ok(),ok(),
        missing,ok(2),ok(),err(2),missing,
        err(2),err(2),err(145),ok(1,259)]
def verify_bytes(blob,bits):
    need(len(blob)==3660,'report length')
    pid,arch,count=struct.unpack_from('<3I',blob)
    need(pid and arch==bits and count==39,'architecture, count')
    for index,row in enumerate(records(bits)):
        actual=struct.unpack_from('<3I',blob,12+12*index)
        need(actual==row,f'call {index+1} {actual} expected {row}')
    need(not any(blob[12+39*12:588]),'unused rows')
    need(blob[588:]==seed[:512]+seed+seed+seed[:512],'six full reads')
    return pid
def diskstate(d):
    final=folder+'/kept.bin'
    names=sorted(n for n in d['files'] if n==folder or n.startswith(folder+'/'))
    need(names==[folder,final],'unexpected final names')
    expected=seed[:512]
    need(d['hashes'][final]['size']==512 and d['hashes'][final]['sha256']==sha(expected) and bytes.fromhex(d['hashes'][final]['hex'])==expected,'replacement bytes')
    metadata=[]
    for path,info in d['hashes'].items():
        if info['size']!=552 or 'hex' not in info:continue
        raw=bytes.fromhex(info['hex'])
        if raw[:8]!=b'M14ENFM1' or dirname.encode() not in raw:continue
        need(sha(raw)==info['sha256'],'metadata digest')
        stored=raw[264:520].split(b'\0')[0].decode()
        attr,reserved=struct.unpack_from('<II',raw,544)
        metadata.append((stored,attr,reserved))
    need(metadata==[(final,2,0)],f'persisted metadata {metadata}')


def inspect(bits):
    key='path'+str(bits)
    obs=read(key+'/observation.json')
    meta=read(key+'/fixtures.json')
    log=(w/key/'boot1.log').read_text()
    hdr=(w/key/'headers.log').read_text()
    need(('IMAGE_FILE_MACHINE_I386' if bits==32 else 'IMAGE_FILE_MACHINE_AMD64') in hdr,'machine')
    need(re.findall('Name: (.*[.]dll)',hdr)==['KERNEL32.dll'],'libraries')
    names=set(re.findall(r'Symbol: (\w+)',hdr))
    tested=set('CreateDirectoryW RemoveDirectoryW DeleteFileW GetFileAttributesW SetFileAttributesW MoveFileW MoveFileExW GetCurrentProcess GetExitCodeProcess'.split())
    need(tested<=names,'exports')
    need(stamp['build']==obs['build'] and 'M7_DESKTOP_READY build='+obs['build'] in log,'boot')
    need(obs['proof']['source_sha256']==obs['proof']['clone_sha256']==read('base.json')['disk'],'clean clone')
    need(not re.search(r'KERNEL_PANIC|QUARANTIN|(?:code|error|status|errno)\W*(?:0x0*45d|1117)\b|ERROR_IO_DEVICE|\b1117\b|M8_PROCESS_FAULT',log,re.I),'guest health')
    need(stamp['runtime']==obs['runtime'] and len(stamp['runtime'])==3,'runtime count')
    def present(d,key,h):need(d['hashes'][key]['sha256']==h,key)
    for k,h in stamp['runtime'].items():
        present(obs['before'],k,h)
        present(obs['boot1-end'],k,h)
    app=meta['pathprobe']
    need(app['arch']==('Intel;1033' if bits==32 else 'x64;1033'),'MSI platform')
    root='/Applications/Windows/'+app['product']+'/'
    docs='/Users/Owner/Documents/'
    report=docs+'report.bin'
    present(obs['before'],'/Users/Owner/Downloads/pathprobe.msi',app['sha256'])
    need(seed==(w/key/'inputs/challenge.bin').read_bytes() and sha(seed)==meta['challenge'],'same file')
    present(obs['before'],docs+'challenge.bin',sha(seed))
    present(obs['boot1-end'],docs+'challenge.bin',sha(seed))
    for phase in ('before','boot1-begin'):
        need(root+'pathprobe.exe' not in obs[phase]['files'],'preinstalled')
        need(report not in obs[phase]['files'],'prewritten')
    for phase in ('review-pathprobe','install-pathprobe','run'):
        need('1117' not in obs[phase]['worker']+obs[phase]['app']['notice'],'1117')
    need(report not in obs['install-pathprobe']['disk']['files'],'prior result')
    present(obs['boot1-end'],root+'pathprobe.exe',app['files']['pathprobe.exe'])
    need(root+'product.bin' in obs['boot1-end']['files'],'receipt')
    need(folder not in obs['install-pathprobe']['disk']['files'],'prior folder')
    diskstate(obs['run']['disk'])
    diskstate(obs['boot1-end'])
    blob=(w/key/'report.bin').read_bytes()
    present(obs['boot1-end'],report,sha(blob))
    need(bytes.fromhex(obs['boot1-end']['hashes'][report]['hex'])==blob,'report bytes')
    pid=num(verify_bytes(blob,bits))
    if bits==32:need('PE32_APP path='+root+'pathprobe.exe pid='+pid in log,'x86 start')
    else:need('PE source path: '+root+'pathprobe.exe' in obs['run']['worker'],'x64 source')
    need('W8_TASK pid='+pid+' owner='+app['product']+' generation='+num(1) in log,'process ownership')
    need('M142_ROOT_EXIT pid='+pid+' code='+num(0) in log,'guest exit')
    for offset in (8,12,32,40,52,124,588,1223,3659):
        changed=bytearray(blob)
        changed[offset]^=1
        try:verify_bytes(changed,bits)
        except ValueError:pass
        else:raise ValueError('mutation undetected at '+str(offset))
    print(key,pid,app['product'],'9 mutations rejected')
    return blob
if __name__=='__main__':
    a,b=inspect(32),inspect(64)
    need(a[8:40]==b[8:40] and a[44:]==b[44:],'other ABI differences')
    print('GetExitCodeProcess(self,NULL) error differs:',struct.unpack_from('<I',a,40)[0],struct.unpack_from('<I',b,40)[0])
    print('38 other records match, 6 x 512 bytes read back per ABI, final hidden file and metadata verified. No observed 1117.')
    rows=read('winref.json')['results']
    for bits in (32,64):
        statuses={r['mode']:r['child_status'] for r in rows if r['bits']==bits}
        need(statuses=={'current':'0x103','null-output':'0xc0000005','null-handle':'0x6'},'host status reference')
    print('Not equivalent on null-output. Windows x86 and x64 recorded 0xc0000005.')
