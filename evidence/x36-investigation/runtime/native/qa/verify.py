"""Independent portable offline checks for the native PE32+ caller and vendor refusal."""
from pathlib import Path
import copy,hashlib,json,re,struct,sys,subprocess
w=Path(__file__).resolve().parent
def read(n):return json.loads((w/n).read_bytes())
def text(n):return (w/n).read_text(encoding="utf-8")
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond: raise ValueError(msg)
def num(x):return f'0x{x:016x}'
pin=read("pin.json")
case=read("fixtures.json")['reader']
base=read("base/base.json")
report='/Users/Owner/Documents/report.bin'
package='/Users/Owner/Downloads/reader.msi'
root='/Applications/Windows/'+case['product']+'/'
def healthy(log):
    need("ENGINE_OS_KERNEL_ENTRY build="+pin["build"] in log,"boot")
    need(not re.search(r"KERNEL_PANIC|QUARANTIN|(?:code|error|status|errno)\W*(?:0x0*45d|1117)\b|ERROR_IO_DEVICE|\b1117\b|M8_PROCESS_FAULT",log,re.I),"health")
def present(disk,path,digest):
    need(path in disk['files'] and disk['hashes'].get(path,{}).get('sha256')==digest,'missing/changed '+path)
def absent(disk,path):need(path not in disk['files'] and path not in disk['hashes'],'unexpected '+path)
def oracle(blob):
    high,low=read('challenge.json')
    need(0xd800<=high<=0xdbff and 0xdc00<=low<=0xdfff,'pair')
    pair=chr(65536+1024*(high-55296)+low-56320)
    # Independent Unicode scalar oracle. A numeric expectation is an error status.
    r='\ufffd'
    tests=[(r,3),(r,3),(r+'X'+r,7),(r+'\U0010ffff',7),(r,0),(1113,0),(1113,4),(1113,4),
           ('\U00010000',4),(pair+'\0',5),(pair+'\0',0),(122,3),(122,2),(1004,8),(1004,8),
           ('a\0b',3),(r,3),(1113,3),('\U0010ffff',4),('\xe9\u2030',5),(r+r+'2\0',8),(pair,0)]
    need(len(blob)==24*len(tests),'report size')
    for index,(value,cap) in enumerate(tests):
        ret,err,data=struct.unpack_from('<II16s',blob,24*index)
        label='case '+str(index)
        need(data[:4]+data[4+cap:]==b'\xa5'*(16-cap),label+' guard')
        if type(value)==int:
            need(ret==0 and err==value,label+' error')
        else:
            expected=value.encode('utf8')
            need(ret==len(expected) and (not cap or data[4:4+cap]==expected),label+' UTF-8/size')
    return len(tests)
def verify(d,log):
    healthy(log)
    need(d['iso']==base['iso']==pin['iso']=='1f9bb269692de54b7127227e147e0e7aedf5c9e04d63218922f18a30f182b3e8','media')
    need(d['build']==base['build']==pin['build']=='fce17bf5220f2ea196c578bbc9e78daa','build')
    need(pin['commit']=='6048c26bece594e7d8686350b4f6c0975f64a560','source')
    need(d['proof']['source_sha256']==d['proof']['clone_sha256']==base['disk'],'clone')
    need(case['arch']=='x64;1033' and list(case['files'])==['reader.exe'],'x64 worker')
    before=d['before']
    need(set(before['files'])==set(base['files'])|{package},'clean inputs')
    need(not any(x.lower().startswith('/applications/windows/') for x in before['files']),'preexisting Windows products')
    need('M7_DESKTOP_READY build='+pin['build'] in log,'desktop')
    need('M8_JOB_FAILED' not in log and log.count('M8_JOB_DONE')==3,'jobs')
    end=0
    for label in ('review-reader','install-reader','run'):
        row=d[label]
        need(row['boot']==1 and end<=row['start']<row['end']<=len(log),'interval')
        end=row['end']
        segment=log[row['start']:end]
        need('M8_JOB_DONE code='+num(0) in segment,'job status')
        if label!='run': absent(row['disk'],report)
        else:
            task=re.search(r'W8_TASK pid=(0x[0-9a-f]+) owner='+re.escape(case['product'])+' generation='+num(1),segment)
            need(task and 'M142_ROOT_EXIT pid='+task[1]+' code='+num(0) in segment,'exit and owner')
            need('PE source path: '+root+'reader.exe' in row['worker'] and 'Mapped PE image: reader.exe ' in row['worker'],'worker')
    for disk in (before,d['boot1-begin'],d['review-reader']['disk'],d['install-reader']['disk'],d['run']['disk'],d['boot1-end']):
        present(disk,package,case['sha256'])
        need(not any(p.startswith('/Applications/Windows/') and p!=root[:-1] and not p.startswith(root) for p in disk['files']),'unexpected installed application')
    absent(before,report)
    for disk in (d['install-reader']['disk'],d['run']['disk'],d['boot1-end']):
        present(disk,root+'reader.exe',case['files']['reader.exe'])
        present(disk,root+'.EngacerMSI/source.msi',case['sha256'])
    blob=bytes.fromhex(d['boot1-end']['hashes'][report]['hex'])
    for disk in (d['run']['disk'],d['boot1-end']):
        present(disk,report,sha(blob))
        need(disk['hashes'][report]['hex']==blob.hex(),'raw bytes')
    return blob
if __name__=='__main__':
    blank=hashlib.sha256()
    block=bytes(1<<20)
    for i in range(2048):blank.update(block)
    need(blank.hexdigest()==base['empty'],'initial disk')
    d=read('native/observation.json')
    log=text('native/boot1.log')
    blob=verify(d,log)
    print('ISO',pin['iso'],'report',sha(blob),'cases',oracle(blob))
    faults=0
    for i in range(22):
        for off in [0,8,23,4 if i in (5,6,7,11,12,13,14,17) else 12]:
            altered=bytearray(blob)
            altered[24*i+off]^=1
            try:oracle(altered)
            except ValueError:faults+=1
            else:raise RuntimeError('missed case alteration '+str((i,off)))
    for bad in [log+'\nERROR_IO_DEVICE 1117\n',log.replace('W8_TASK','removed'),log.replace('M8_JOB_DONE','M8_JOB_FAILED')]:
        try:verify(d,bad)
        except ValueError:faults+=1
        else:raise RuntimeError('missed serial alteration')
    for path in [report,package,root+'reader.exe',root+'.EngacerMSI/source.msi']:
        bad=copy.deepcopy(d)
        bad['boot1-end']['hashes'][path]['sha256']='0'*64
        try:verify(bad,log)
        except ValueError:faults+=1
        else:raise RuntimeError('missed file alteration '+path)
    print('Rejected native evidence changes',faults,flush=True)
    subprocess.run([sys.executable,'-B',w/'verify_firefox.py'],check=True)


