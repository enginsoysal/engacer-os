from pathlib import Path
import struct,hashlib,json,re
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
def num(x):return f'0x{x:016x}'
lo=-(2**31)
hi=2**31-1
marker=0x4ab251ed
seed=(w/'challenge.bin').read_bytes()
ref=read('reference.json')
stamp=read('native.json')
need(stamp['source']=='01b284dd3a936de5dcbba22d82f6c37071923651','kernel source')
need(len(seed)==ref['inputBytes'],'challenge size')
inputs=list(struct.iter_unpack('<iii',seed[:3072]))
def scale(t):
    a,b,c=t
    if not c:return -1
    if not a or not b:return 0
    if a==lo or b==lo:return -1
    q,r=divmod(abs(a*b),abs(c))
    q+=2*r>=abs(c)
    if q>hi:return -1
    return -q if a*b*c<0 else q
answers=[scale(t) for t in inputs]
need(answers==ref['muldiv'],'integer oracle differs from Windows')
folders=['C:\\Windows\\System32']*2+['C:\\Windows']*4
expected_lengths=(7,4,6,3,0,0,0,0,1,1,8299,4299)
def verify_bytes(blob,bits):
    need(len(blob)==3432,'report length')
    pid,arch,version,count=struct.unpack_from('<4I',blob)
    need(pid and arch==bits,'architecture')
    need(version==((7601<<16)|(1<<8)|6),'version profile')
    need(count==3072 and blob[16:20]==seed[count:count+4],'file offset')
    for idx,expect in enumerate([(len(seed),0,0),(len(seed),0,marker),(len(seed),0,0),(0xffffffff,6,marker),(0xffffffff,6,marker)]):
        row=struct.unpack_from('<3I',blob,20+idx*12)
        need(row==expect,f'GetFileSize {idx} {row} expected {expect}')
    lengths=struct.unpack_from('<12I',blob,80)
    need(lengths==expected_lengths,f'lstrlen {lengths}')
    for i,actual in enumerate(struct.unpack_from('<256i',blob,128)):
        need(actual==answers[i],f'MulDiv {inputs[i]} {actual} expected {answers[i]}')
    for i,folder in enumerate(folders):
        for j,cap in enumerate((0,len(folder),len(folder)+1,28,28)):
            n,rc,err,buf=struct.unpack_from('<3I64s',blob,1152+76*(5*i+j))
            want=bytearray(x^0xa9 for x in range(64))
            if j<2:value=len(folder)+1
            elif j==4:value=0
            else:
                value=len(folder)
                encoded=(folder+'\0').encode('utf-16le' if i%2 else 'ascii')
                want[4:4+len(encoded)]=encoded
            need((n,rc,err)==(cap,value,87 if j==4 else marker),f'directory {i},{j} cap {n}, result {rc}, error {err}')
            need(buf==want,f'directory buffer or guard {i},{j}')
    return pid
def inspect(bits):
    key='shared'+str(bits)
    obs=read(key+'/observation.json')
    meta=read(key+'/fixtures.json')
    log=(w/key/'boot1.log').read_text()
    hdr=(w/key/'headers.log').read_text()
    need(('IMAGE_FILE_MACHINE_I386' if bits==32 else 'IMAGE_FILE_MACHINE_AMD64') in hdr,'machine')
    need(re.findall('Name: (.*[.]dll)',hdr)==['KERNEL32.dll'],'libraries')
    names=set(re.findall(r'Symbol: (\w+)',hdr))
    tested=set('MulDiv GetVersion GetFileSize lstrlenA lstrlenW GetSystemDirectoryW GetWindowsDirectoryW GetSystemWindowsDirectoryW GetSystemDirectoryA GetWindowsDirectoryA GetSystemWindowsDirectoryA'.split())
    need(tested<=names,'exports')
    need(stamp['build']==obs['build'] and 'M7_DESKTOP_READY build='+obs['build'] in log,'boot')
    need(obs['proof']['source_sha256']==obs['proof']['clone_sha256']==read('base.json')['disk'],'clean clone')
    need(not re.search(r'KERNEL_PANIC|QUARANTIN|(?:code|error|status|errno)\W*(?:0x0*45d|1117)\b|ERROR_IO_DEVICE|\b1117\b|M8_PROCESS_FAULT',log,re.I),'guest health')
    need(stamp['runtime']==obs['runtime'] and len(stamp['runtime'])==3,'runtime count')
    def present(d,key,h):need(d['hashes'][key]['sha256']==h,key)
    for k,h in stamp['runtime'].items():
        present(obs['before'],k,h)
        present(obs['boot1-end'],k,h)
    app=meta['sharedprobe']
    need(app['arch']==('Intel;1033' if bits==32 else 'x64;1033'),'MSI platform')
    root='/Applications/Windows/'+app['product']+'/'
    docs='/Users/Owner/Documents/'
    report=docs+'report.bin'
    present(obs['before'],'/Users/Owner/Downloads/sharedprobe.msi',app['sha256'])
    need(seed==(w/key/'inputs/challenge.bin').read_bytes() and sha(seed)==meta['challenge'],'same file')
    present(obs['before'],docs+'challenge.bin',sha(seed))
    present(obs['boot1-end'],docs+'challenge.bin',sha(seed))
    for phase in ('before','boot1-begin'):
        need(root+'sharedprobe.exe' not in obs[phase]['files'],'preinstalled')
        need(report not in obs[phase]['files'],'prewritten')
    for phase in ('review-sharedprobe','install-sharedprobe','run'):
        need('1117' not in obs[phase]['worker']+obs[phase]['app']['notice'],'1117')
    need(report not in obs['install-sharedprobe']['disk']['files'],'prior result')
    present(obs['boot1-end'],root+'sharedprobe.exe',app['files']['sharedprobe.exe'])
    need(root+'product.bin' in obs['boot1-end']['files'],'receipt')
    blob=(w/key/'report.bin').read_bytes()
    present(obs['boot1-end'],report,sha(blob))
    need(bytes.fromhex(obs['boot1-end']['hashes'][report]['hex'])==blob,'report bytes')
    pid=num(verify_bytes(blob,bits))
    if bits==32:need('PE32_APP path='+root+'sharedprobe.exe pid='+pid in log,'x86 start')
    else:need('PE source path: '+root+'sharedprobe.exe' in obs['run']['worker'],'x64 source')
    need('W8_TASK pid='+pid+' owner='+app['product']+' generation='+num(1) in log,'process ownership')
    need('M142_ROOT_EXIT pid='+pid+' code='+num(0) in log,'guest exit')
    for offset in (8,16,20,20+3*12+4,84,128+5*4,1152+12,1152+76*2+16,1152+76*4+8):
        changed=bytearray(blob)
        changed[offset]^=1
        try:verify_bytes(changed,bits)
        except ValueError:pass
        else:raise ValueError('mutation undetected at '+str(offset))
    print(key,pid,app['product'],'9 mutations rejected')
    return blob[8:]
if __name__=='__main__':
    a,b=inspect(32),inspect(64)
    need(a==b,'different ABI effects')
    print(len(a),'identical result bytes, 256 MulDiv, 12 string lengths, 30 directory checks, 5 file size checks and compatibility profile per ABI. No observed 1117.')

