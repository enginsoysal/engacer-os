"""Offline observations and control mutations. This does not start QEMU."""
import json,re,hashlib,copy,sys
from pathlib import Path
w=Path(__file__).resolve().parent
def sha(data):return hashlib.sha256(data).hexdigest()
def need(x,reason):
    if not x:raise ValueError(reason)
def load(path):
    return json.loads((w/(path+'.json')).read_bytes())
def inspect():
    for name,pin in load('build')['source'].items():
        data=(w/'source'/name).read_bytes()
        need(hashlib.sha1(b'blob '+str(len(data)).encode()+b'\0'+data).hexdigest()==pin,name)
    fs=load('fixture')
    pin=load('source')['pin']
    p=load('source')['proof']
    need(p['source_sha256']==p['clone_sha256'],'disk clone')
    exe='/Applications/Windows/'+fs['guid']+'/'+fs['exe']
    original=fs['prefix'].encode()
    edited=original+fs['addition'].encode()
    need(original and edited!=original,'workload')
    doc='/Users/Owner/Documents/'
    one,two,three=[doc+k+'.txt' for k in ('sample','result','cancel')]
    need(load('build')['sha256']==fs['files'][fs['exe']],'editor SHA')
    records={k:load(k+'-disk') for k in ('installed','saved','cold')}
    logs={k:(w/(k+'.log')).read_text(encoding='utf8') for k in ('normal','edit','reopen')}
    windows={k:load(k) for k in ('opened','edited','cancelled','saved','reopened')}
    source={k:(w/(k+'.txt')).read_text(encoding='utf8') for k in ('start','restart')}
    def validate(records,logs,windows,source):
        initial=records['installed']
        need(initial[exe]==fs['files'][fs['exe']] and initial['/Users/Owner/Downloads/TextEditor.msi']==fs['msi'],'inputs changed')
        need(two not in initial and three not in initial and initial[one]==sha(original),'input document')
        for label in ('saved','cold'):
            need(records[label]=={**initial,two:sha(edited)},label+' disk')
            need((w/(label+'-sample.txt')).read_bytes()==original and (w/(label+'-result.txt')).read_bytes()==edited,'physical document bytes')
        for k,log in logs.items():
            n=2 if k=='normal' else 1
            need('M7_DESKTOP_READY build='+pin['build'] in log,k+' build identity')
            need(not re.search(r'QUARANTIN|(?:code|error|status|errno)\W*(?:0x0*45d|1117)\b|ERROR_IO_DEVICE',log,re.I),k+' storage')
            need(log.count('M8_CPL3_CREATED')==n and log.count('M8_JOB_DONE code=0x0000000000000000')==n and 'M8_JOB_FAILED' not in log,k+' guest jobs')
            need(not load(k+'-1117'),k+' detected storage issue')
        for k,text in source.items():
            need('PE source path: '+exe+'\n' in text,k+' executable path')
            need(re.findall('source-fnv32=([0-9]+)',text)==[str(fs['mapped_fnv32'])],k+' executable fingerprint')
        for k,rows in windows.items():
            root,=[v for v in rows if v['class_name']=='MainWndClass' and v['visible']]
            field,=[v for v in rows if v['class_name'].lower()=='edit' and v['parent']==root['handle'] and v['visible']]
            need([z['text'] for z in field['surface']]==[(original if k=='opened' else edited).decode()],k+' drawn string')
        need(any(v['title']=='Information' and v['class_name']=='#32770' for v in windows['saved']),'save dialog')
    args=records,logs,windows,source
    validate(*args)
    rejected={}
    for mutation in ('wrong output','unexpected write','wrong reopened text','unrelated process','storage error'):
        r,l,v,s=copy.deepcopy(args)
        if mutation=='wrong output':r['saved'][two]=sha(original)
        if mutation=='unexpected write':r['cold'][three]=sha(edited)
        if mutation=='wrong reopened text':next(a for a in v['reopened'] if a['class_name'].lower()=='edit')['surface'][0]['text']=original.decode()
        if mutation=='unrelated process':s['restart']=''
        if mutation=='storage error':l['reopen']+='\nError=1117\n'
        try:validate(r,l,v,s)
        except ValueError as ex:rejected[mutation]=str(ex)
        else:raise ValueError('accepted '+mutation)
    return dict(pin=pin,editor=exe,input=sha(original),edited=sha(edited),rejected=rejected)
if __name__=='__main__':print(json.dumps(inspect(),indent=2))

