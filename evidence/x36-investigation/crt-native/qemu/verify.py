from pathlib import Path
import json,re,hashlib,struct
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
def num(x):return f'0x{x:016x}'
N=4097
big=(2<<20)+73
def expected(data,seed,pid):
    header=struct.unpack_from('<20I',data)
    addresses=struct.unpack('<4097I',data[80:])
    need(len(set(addresses))<N,'no address reused')
    a,b,c,large=header[2],header[3],header[4],header[8]
    def disjoint(base,size,live):
        need(base and base%8==0 and base+size<=1<<32,'alignment or span')
        for other,count in live:
            need(base+size<=other or base>=other+count,'intersecting live blocks')
    held=[(a,23),(b,4099),(c,65537)]
    for i,(base,size) in enumerate(held):disjoint(base,size,held[:i])
    disjoint(large,big,held[::2])
    digest=2166136261
    def val(tag,pos):return (seed[(pos+tag)%32]^(pos*71+tag*17)^(pos//256))%256
    def fold(tag,count):
        nonlocal digest
        for i in range(count):
            digest=((digest^val(tag,i))*16777619)%(1<<32)
        return digest
    for i,base in enumerate(addresses):
        size=1+(seed[i%32]+13*i)%129
        disjoint(base,size,held)
        fold(10+i,size)
    loop=digest
    fold(1,23);fold(2,4099);kept=fold(3,65537)
    bulk=fold(4,big);fold(1,23);end=fold(3,65537)
    need(header[16]>0 and header[16]%4==0,'unaligned guest stack')
    seq=(pid,1,a,b,c,4+2*N,loop,kept,large,val(4,0),val(4,big-1),0,bulk,end,11+2*N,0,header[16],N,big,seed[31])
    for i,(actual,wanted) in enumerate(zip(header,seq)):
        need(actual==wanted,f'word {i} expected {wanted} got {actual}')
    print('cycles',len(addresses),'distinct recycled addresses',len(set(addresses)),'cdecl checks',seq[14],'large bytes',big,'digests',*[hex(x) for x in (loop,kept,bulk,end)])
def check():
    stamp=read("native.json")
    need(stamp['source']=='b4bcdf36bdb29521040f1c2d6be52560ba9704bd','kernel')
    for key in ('crtcheck','crtdamaged'):
        obs=read(key+'/observation.json')
        meta=read(key+'/fixtures.json')
        seed=(w/key/'inputs/challenge.bin').read_bytes()
        log=(w/key/'boot1.log').read_text()
        hdr=(w/key/'headers.log').read_text()
        need('ImageBase: 0x400000' in hdr and 'IMAGE_FILE_MACHINE_I386' in hdr and 'IMAGE_FILE_RELOCS_STRIPPED' in hdr,'fixed image')
        need(re.findall('Name: (.*[.]dll)',hdr)==['KERNEL32.dll','MSVCRT.dll'],'import libraries')
        need(re.findall('Symbol: (\\w+)',hdr.split('Name: MSVCRT.dll')[-1])==['free','malloc'],'cdecl imports')
        need(len(seed)==32 and sha(seed)==meta['challenge'],'seed')
        need(stamp['build']==obs['build'] and 'M7_DESKTOP_READY build='+obs['build'] in log,'boot')
        need(obs['proof']['source_sha256']==obs['proof']['clone_sha256']==read('base.json')['disk'],'clean clone')
        need(not re.search(r'KERNEL_PANIC|QUARANTIN|(?:code|error|status|errno)\W*(?:0x0*45d|1117)\b|ERROR_IO_DEVICE|\b1117\b|M8_PROCESS_FAULT',log,re.I),'guest health')
        need(stamp['runtime']==obs['runtime'] and len(stamp['runtime'])==3,'runtime count')
        def present(d,key,h):need(d['hashes'][key]['sha256']==h,key)
        for k,h in stamp['runtime'].items():
            present(obs['before'],k,h)
            present(obs['boot1-end'],k,h)
        app=meta['crtprobe']
        root='/Applications/Windows/'+app['product']+'/'
        docs='/Users/Owner/Documents/'
        report=docs+'report.bin'
        present(obs['before'],'/Users/Owner/Downloads/crtprobe.msi',app['sha256'])
        present(obs['before'],docs+'challenge.bin',sha(seed))
        for phase in ('before','boot1-begin'):
            need(root+'crtprobe.exe' not in obs[phase]['files'],'preinstalled')
            need(report not in obs[phase]['files'],'prewritten')
        for phase in ('review-crtprobe','install-crtprobe','run'):
            need('1117' not in obs[phase]['worker']+obs[phase]['app']['notice'],'1117')
        need(report not in obs['install-crtprobe']['disk']['files'],'prior result')
        present(obs['boot1-end'],root+'crtprobe.exe',app['files']['crtprobe.exe'])
        need(root+'product.bin' in obs['boot1-end']['files'],'receipt')
        match=re.search(r'PE32_APP path='+re.escape(root+'crtprobe.exe')+r' pid=(0x[0-9a-f]+)',log)
        need(match,'x86 start')
        pid=match[1]
        need('W8_TASK pid='+pid+' owner='+app['product']+' generation='+num(1) in log,'process ownership')
        want=0 if key=='crtcheck' else 74
        need('M142_ROOT_EXIT pid='+pid+' code='+num(want) in log,'guest exit')
        if want:
            need(report not in obs['boot1-end']['files'],'false completion')
            print('Damaged fixture detected a changed byte, exit 74. No report.')
        else:
            data=(w/key/'report.bin').read_bytes()
            present(obs['boot1-end'],report,sha(data))
            need(bytes.fromhex(obs['boot1-end']['hashes'][report]['hex'])==data,'raw report')
            need('cycles' in obs['run']['worker'] and 'reported' in obs['run']['worker'],'progress')
            expected(data,seed,int(pid,16))
    print('No 1117 signature in either recorded boot or Windows job output.')
if __name__=='__main__':check()


