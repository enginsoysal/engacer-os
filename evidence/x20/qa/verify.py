"""Check the QEMU observations against an independent PE reader and page walk."""
import json,re,struct,copy
from fixtures import sha,w,cases,pefile
from oracle import expect,need,get
from run import trials
def read(n):return json.loads((w/n).read_bytes())
def text(n):return (w/n).read_text(encoding='utf8')
pin=read('pin.json')
fixtures=read('fixtures.json')
base=read('base/base.json')
target='/Users/Owner/Downloads/candidate.exe'
def log_ok(log):
    need('ENGINE_OS_KERNEL_ENTRY build='+pin['build'] in log,'boot')
    need(not re.search(r'KERNEL_PANIC|QUARANTIN|(?:code|error|status|errno)\W*(?:0x0*45d|1117)\b|ERROR_IO_DEVICE|\b1117\b',log,re.I),'guest health')
def read_images():
    result={}
    for name in cases:
        b=(w/'inputs'/(name+'.bin')).read_bytes()
        need(sha(b)==fixtures['hashes'][name],'input bytes')
        result[name]=b
    b=result['beta']
    pe=pefile.PE(data=b)
    need(b[:-17]==result['truncated'] and pe.sections[-1].PointerToRawData+pe.sections[-1].SizeOfRawData==len(b),'truncate fixture')
    def changed(name,offset,length,val):
        need(result[name]==b[:offset]+val.to_bytes(length,'little')+b[offset+length:],'fixture '+name)
    changed('overlap',pe.sections[2].get_file_offset()+12,4,pe.sections[1].VirtualAddress)
    changed('badimport',pe.DIRECTORY_ENTRY_IMPORT[0].struct.get_file_offset()+12,4,pe.OPTIONAL_HEADER.SizeOfImage+64)
    changed('badreloc',pe.DIRECTORY_ENTRY_BASERELOC[0].struct.get_file_offset()+8,2,0x7123)
    return result
images=read_images()
def check(name,d,log,ram):
    log_ok(log)
    case=name.removesuffix('-plain')
    data=images[case]
    need(d['iso']==pin['iso'] and d['build']==pin['build'],'media')
    need(d['proof']['source_sha256']==d['proof']['clone_sha256']==base['disk'],'clone')
    need(d['target']==target and d['sha256']==sha(data) and d['bytes']==len(data),'payload')
    for s in ('before','after'):
        need(d[s]['hashes'][target]==dict(sha256=sha(data),size=len(data)),'disk')
        need(not any(k.startswith('/Applications/Windows/') for k in d[s]['files']),'installation')
    need('M7_DESKTOP_READY build='+pin['build'] in log and 'M128_PICKER_OPEN purpose=0x0000000000000006' in log,'picker')
    callers=re.findall(r'M8_CPL3_CREATED command=0x0*5 pid=(0x[0-9a-f]+)',log)
    need(len(callers)==1 and log.count('M8_CPL3_CREATED')==1 and 'MSI_CHILD_STARTED' not in log,'CPL3')
    need(log.count('M142_ROOT_EXIT pid='+callers[0])==1 and log.count('M8_JOB_')==1,'termination')
    stats=[dict(re.findall(r'(\w+)=(\w+)',l)) for l in log.splitlines() if l.startswith('W8_RESOURCES ')]
    need([v['event'] for v in stats]==['created','exit'],'worker resources')
    first,last=stats
    need(first['pid']==last['pid']==callers[0] and first['pages']==last['pages'] and
         int(first['slots'],16)==int(last['slots'],16)==1 and
         int(last['slots_peak'],16)==(1 if case in ('truncated','overlap') else 2),'resource cleanup')
    def rows(kind):
        return [s.split()[1:] for s in log.splitlines() if s.startswith('PE32_'+kind+' ')]
    def nums(kind):
        return [[int(value,16) for value in row] for row in rows(kind)]
    if case not in ('alpha','beta'):
        phase={'truncated':'headers','overlap':'headers','badimport':'imports','badreloc':'mapping'}[case]
        need(rows('REJECT')==[[phase]] and not rows('READY') and not rows('PAGE'),'rejection')
        need('M8_JOB_FAILED code=0x0000000000000001' in log and 'PE32 mapped' not in d['worker'],'failure')
        need(('PE32 import table invalid' if phase=='imports' else 'PE32 image layout or relocation invalid') in d['worker'],'reason')
        need(len(rows('MAP'))==int(phase!='headers'),'phase')
        return
    need('M8_JOB_DONE code=0x0000000000000000' in log and not rows('REJECT'),'completion')
    need(len(rows('MAP'))==1,'map')
    pid,va,pref,entry,size,root=nums('MAP')[0]
    need(pid>0 and pid!=int(callers[0],16) and root>0 and root%4096==0,'separate process')
    need(nums('READY')==[[pid]],'ready')
    ref,image=expect(data,fixtures['markers'])
    need(json.loads(json.dumps(ref))==read(case+'-reference.json'),'pefile evidence')
    need([va,pref,entry,size]==[ref[k] for k in ['base','preferred','entry','size']],'headers')
    need(nums('SECTION')==ref['sections'],'sections')
    need(nums('FIXUP')==ref['fixups'],'relocations')
    need([r[:2]+[int(x,16) for x in r[2:]] for r in rows('IMPORT')]==ref['imports'],'imports')
    pages=nums('PAGE')
    need(len(pages)==len(set(p for _,p,_ in pages))==len(ref['flags']),'distinct pages')
    need({v:f for v,p,f in pages}==ref['flags'],'page permissions')
    need(all(0<p<512*1024**2 and p%4096==0 for _,p,_ in pages),'physical page')
    need('PE32 mapped in an isolated address space. No program started.' in d['worker'] and
         f"Base: {va}  Image bytes: {size}  Sections: {len(ref['sections'])}  Entry RVA: {entry}" in d['worker'],'report')
    need(d['instrumented']==(case==name),'run type')
    if not d['instrumented']:
        need('qmp' not in d and not ram,'plain')
        return ref
    q=d['qmp']
    need(q['status']==dict(running=False,status='debug') and q['breakpoint'] in q['rip'] and d['halt'].startswith('T05'),'breakpoint')
    need(root not in q['cr3s'],'separate translation root')
    observed=bytearray()
    for v,p,flags in pages:
        leaf=f'page-{v:08x}.bin'
        P=root
        entries=q['tables'][leaf]
        need(len(entries)==4,'page levels')
        for shift,(slot,val) in zip((39,30,21,12),entries):
            need(slot==P+8*((v>>shift)&511) and val&5==5 and not val&128,'walk')
            if shift>12:need(val&7==7 and not val&(1<<63),'upper level permissions')
            P=val&0xffffffffff000
        need(P==p and val&((1<<63)|7)==flags,'PTE')
        need(len(ram[leaf])==4096,'page length')
        if v>=va:
            need(v==va+len(observed),'order')
            observed.extend(ram[leaf])
    need(observed==image,'mapped bytes')
    for rva,ptr,expected in ref['known']:
        need(get(observed,rva)==ptr and get(observed,ptr-va)==expected,'actual pointer')
    for _,api,iat,address in ref['imports']:
        offset=address-0x40000000
        expected=struct.pack('<BI3BH',0xb8,0x14100000+offset//16,0xcd,0x80,0xc2,4 if api=='ExitProcess' else 0)
        need(ram['page-40000000.bin'][offset:offset+10]==expected,'thunk')
    return ref
def capture(name):
    d=read(name+'/observation.json')
    log=text(name+'/guest.log')
    ram={f.name:f.read_bytes() for f in (w/name).glob('page-*.bin')}
    return d,log,ram
def reject_mutations(name,d,log,ram):
    altered=['media','disk','input','clone','1117','45d','quarantine','caller','worker','exit','cleanup']
    if name.removesuffix('-plain') in ('alpha','beta'):
        altered+=['map','ready','page','section','import','fixup']
        if ram:altered+=['debug','pte','root','pointer','thunk','data','text']
    else:altered+=['reject','premature-ready']
    for key in altered:
        a=copy.deepcopy(d)
        s=log
        mem=dict(ram)
        if key=='media':a['iso']='0'*64
        elif key=='input':a['sha256']='0'*64
        elif key=='disk':a['after']['hashes'][target]['size']-=1
        elif key=='clone':a['proof']['source_sha256']='0'*64
        elif key=='1117':s+='\nError 1117\n'
        elif key=='45d':s+='\nstatus=0x0000045d\n'
        elif key=='quarantine':s+='\nIO_QUARANTINE\n'
        elif key=='cleanup':s=s.replace('W8_RESOURCES event=exit','MISSING')
        elif key=='caller':s=s.replace('M8_CPL3_CREATED','OTHER')
        elif key=='worker':a['worker']=''
        elif key=='exit':s=s.replace('M8_JOB_','OTHER_')
        elif key=='premature-ready':s+='\nPE32_READY 0x9\n'
        elif key=='debug':a['qmp']['status']['running']=True
        elif key=='pte':a['qmp']['tables']['page-41001000.bin'][-1][-1]^=2
        elif key=='root':a['qmp']['tables']['page-41001000.bin'][0][0]+=8
        elif key in ('pointer','thunk','data','text'):
            fn,off={'pointer':('41003000',12),'thunk':('40000000',0),'data':('41003000',0),'text':('41001000',0)}[key]
            p='page-'+fn+'.bin'
            b=bytearray(ram[p])
            b[off]^=1
            mem[p]=bytes(b)
        else:s=s.replace('PE32_'+key.upper()+' ','OMITTED ',1)
        try:check(name,a,s,mem)
        except ValueError:pass
        else:raise ValueError('mutation escaped '+name+': '+key)
    return altered
def check_base():
    log=text('base/install.log')
    log_ok(log)
    need('M6_INSTALL_PASS' in log,'installation')
    need(base['empty']=='a7c744c13cc101ed66c29f672f92455547889cc586ce6d44fe76ae824958ea51','blank 2 GiB')
    need(base['iso']==pin['iso'] and base['build']==pin['build'],'media')
    need(target not in base['files'],'stale input')
def verify():
    check_base()
    found={}
    mutations=0
    for name in trials:
        values=capture(name)
        found[name]=check(name,*values)
        altered=reject_mutations(name,*values)
        print(name,'rejected mutations',altered)
        mutations+=len(altered)
    a,b=found['alpha'],found['beta']
    need(a['known'][0]==b['known'][0] and a['preferred']<a['base']<b['preferred'],'cross-image pointer')
    for key in ('alpha','beta'):need(found[key]==found[key+'-plain'],'plain replay')
    names=set()
    for line in text('SHA256SUMS').splitlines():
        checksum,path=line.split('  ')
        need((w/path).resolve().is_relative_to(w) and path not in names and sha((w/path).read_bytes())==checksum,'integrity '+path)
        names.add(path)
    for name in trials:
        for path in ('guest.log','observation.json','selected.png','result.png',*capture(name)[2]):
            need(name+'/'+path in names,'missing '+path)
    for path in ['oracle.py','fixtures.py','probe.c','base.py','monitor.py','capture.py','trial.py','verify.py','fixtures.json','pin.json','base/base.json','base/install.log','base/installed.png','alpha-reference.json','beta-reference.json',*['inputs/'+k+'.bin' for k in cases]]:
        need(path in names,'missing '+path)
    print('verified',len(names),'checksums, rejected',mutations,'altered observations')
if __name__=='__main__':verify()
