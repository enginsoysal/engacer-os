from pathlib import Path
import struct,hashlib,json,re
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
def num(x):return f'0x{x:016x}'
seed=(w/'challenge.bin').read_bytes()
stamp=read('native.json')
need(stamp['source']=='743cc997f317de847336864f5df0aad3882129f7','source')
vectors=read('vectors.json')
ref=read('reference.json')
need(seed==b''.join(struct.pack('<IIIiiI128s',x['kind'],x['cp'],x['flags'],x['n'],x['capacity'],x['opt'],bytes.fromhex(x['data'])) for x in vectors),'challenge')
need(ref['input_sha']==sha(seed) and len(ref['values'])==len(vectors)==149,'reference')
guard=bytes(i^0xb7 for i in range(80))
marker=0x5c563213
def sign(a,b):return (a>b)-(a<b)
def oracle(x):
    k,cp,f,n,c,opt=[x[t] for t in ['kind','cp','flags','n','capacity','opt']]
    data=bytes.fromhex(x['data'])
    sub=marker
    def answer(value,error=0,raw=b''):
        return [value,error,sub,(guard[:4]+raw+guard[4+len(raw):]).hex()]
    if k==5:return answer(sign(*struct.unpack('<QQ',data)))
    if k>=2:
        def z(b):return b.decode('utf-16le').split('\0')[0]
        left,right=z(data[:64]),z(data[64:])
        if k==4:return answer(sign(left,right))
        return answer(1,0,((left if k==2 else left+right)+'\0').encode('utf-16le'))
    if not n or opt&12 or (cp==65001 and opt&3):return answer(0,87)
    if n==-1:
        if k:n=next(i+1 for i in range(len(data)//2) if data[2*i:2*i+2]==b'\0\0')
        else:n=data.index(0)+1
    buf=data[:n*(k+1)]
    codec='cp1252' if cp==1252 else 'utf8'
    source='utf-16le' if k else codec
    target=codec if k else 'utf-16le'
    err=0
    try:
        text=buf.decode(source,'strict' if f else 'replace')
    except UnicodeDecodeError as ex:
        err=1113
        text=buf[:ex.start].decode(source)
    raw=b''
    if opt&1:sub=0
    for ch in text:
        try:unit=ch.encode(target)
        except UnicodeEncodeError:unit=b'!' if opt&2 else b'?';sub=1
        if c and len(raw)+len(unit)>c*(2-k):err=122;break
        raw+=unit
    return answer(0 if err else len(raw)//(2-k),err,raw if c else b'')
def decode(blob):
    return [[r,e,s,b.hex()] for r,e,s,b in struct.iter_unpack('<iII80s',blob[12:])]
def diff(rows,reference):
    result=[]
    for i,(r,b) in enumerate(zip(rows,reference)):
        if r==b:continue
        pos=[j for j,(p,q) in enumerate(zip(bytes.fromhex(r[3]),bytes.fromhex(b[3]))) if p!=q]
        result.append(dict(name=vectors[i]['name'],actual=r[:3],reference=b[:3],different_bytes=pos))
    return result
def payload(blob,bits):
    pid,arch,count=struct.unpack_from('<3I',blob)
    need(pid and arch==bits and count==len(vectors) and len(blob)==12+92*count,'identity or length')
    rows=decode(blob)
    for x,row in zip(vectors,rows):
        b=bytes.fromhex(row[3])
        k=x['kind']
        extent=x['capacity']*(2-k) if k<2 else 72 if k in (2,3) else 0
        need(b[:4]==guard[:4] and b[4+extent:]==guard[4+extent:],'guard '+x['name'])
    return pid,rows


def inspect(bits):
    key='text'+str(bits)
    obs=read(key+'/observation.json')
    meta=read(key+'/fixtures.json')
    log=(w/key/'boot1.log').read_text()
    hdr=(w/key/'headers.log').read_text()
    need(('IMAGE_FILE_MACHINE_I386' if bits==32 else 'IMAGE_FILE_MACHINE_AMD64') in hdr,'machine')
    need(re.findall('Name: (.*[.]dll)',hdr)==['KERNEL32.dll'],'libraries')
    names=set(re.findall(r'Symbol: (\w+)',hdr))
    tested=set('MultiByteToWideChar WideCharToMultiByte lstrcpyW lstrcatW lstrcmpW CompareFileTime'.split())
    need(tested<=names,'exports')
    need(stamp['build']==obs['build'] and 'M7_DESKTOP_READY build='+obs['build'] in log,'boot')
    need(obs['proof']['source_sha256']==obs['proof']['clone_sha256']==read('base.json')['disk'],'clean clone')
    need(not re.search(r'KERNEL_PANIC|QUARANTIN|(?:code|error|status|errno)\W*(?:0x0*45d|1117)\b|ERROR_IO_DEVICE|\b1117\b|M8_PROCESS_FAULT',log,re.I),'guest health')
    need(stamp['runtime']==obs['runtime'] and len(stamp['runtime'])==3,'runtime count')
    def present(d,key,h):need(d['hashes'][key]['sha256']==h,key)
    for k,h in stamp['runtime'].items():
        present(obs['before'],k,h)
        present(obs['boot1-end'],k,h)
    app=meta['textprobe']
    need(app['arch']==('Intel;1033' if bits==32 else 'x64;1033'),'MSI platform')
    root='/Applications/Windows/'+app['product']+'/'
    docs='/Users/Owner/Documents/'
    report=docs+'report.bin'
    present(obs['before'],'/Users/Owner/Downloads/textprobe.msi',app['sha256'])
    need(seed==(w/key/'inputs/challenge.bin').read_bytes() and sha(seed)==meta['challenge'],'same file')
    present(obs['before'],docs+'challenge.bin',sha(seed))
    present(obs['boot1-end'],docs+'challenge.bin',sha(seed))
    for phase in ('before','boot1-begin'):
        need(root+'textprobe.exe' not in obs[phase]['files'],'preinstalled')
        need(report not in obs[phase]['files'],'prewritten')
    for phase in ('review-textprobe','install-textprobe','run'):
        need('1117' not in obs[phase]['worker']+obs[phase]['app']['notice'],'1117')
    need(report not in obs['install-textprobe']['disk']['files'],'prior result')
    present(obs['boot1-end'],root+'textprobe.exe',app['files']['textprobe.exe'])
    need(root+'product.bin' in obs['boot1-end']['files'],'receipt')
    blob=(w/key/'report.bin').read_bytes()
    present(obs['boot1-end'],report,sha(blob))
    need(bytes.fromhex(obs['boot1-end']['hashes'][report]['hex'])==blob,'report bytes')
    process,rows=payload(blob,bits)
    pid=num(process)
    live=obs['live']
    need(live['beforeExit'] and 'M142_ROOT_EXIT' not in live['log'] and 'M8_CPL3_CREATED' in live['log'],'live log window')
    need(f'report {len(rows):08x} bytes {len(blob):08x} pid {process:08x}' in live['worker'],'live report')
    present(live['disk'],report,sha(blob))
    if bits==32:need('PE32_APP path='+root+'textprobe.exe pid='+pid in log,'x86 start')
    else:need('PE source path: '+root+'textprobe.exe' in obs['run']['worker'],'x64 source')
    need('W8_TASK pid='+pid+' owner='+app['product']+' generation='+num(1) in log,'process ownership')
    need('M142_ROOT_EXIT pid='+pid+' code='+num(0) in log,'guest exit')
    for offset in (8,12,16,20,24,315,523,999,len(blob)-1):
        changed=bytearray(blob)
        changed[offset]^=1
        try:_,altered=payload(changed,bits)
        except ValueError:continue
        reference=[oracle(x) for x in vectors]
        need(diff(altered,reference)!=diff(rows,reference),'mutation not detected')
    print(key,pid,app['product'],'9 mutations detected')
    return rows
if __name__=='__main__':
    a,b=inspect(32),inspect(64)
    expected=[oracle(x) for x in vectors]
    observed=dict(x86_x64=diff(a,b),x86_python=diff(a,expected),x64_python=diff(b,expected),x86_windows=diff(a,ref['values']),x64_windows=diff(b,ref['values']))
    for k,v in observed.items():
        print(k,'exact matches',len(vectors)-len(v),'differences',len(v),[i['name'] for i in v])
    if (w/'comparison.json').exists():need(read('comparison.json')==observed,'observation changed')
    else:(w/'comparison.json').write_text(json.dumps(observed,indent=2))
    print('No 1117 signature in either recorded boot or job output.')

