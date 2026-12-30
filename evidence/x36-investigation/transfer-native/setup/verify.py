from pathlib import Path
import struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(cond,msg):
    if not cond:raise ValueError(msg)
stamp=read('native.json')
need(stamp['profile']=='distros/engacer-m14-api10.json','profile')
need(stamp['source']=='518886ebb97374f305536824cb3cc1a3a3b9bb2c','source')
challenge=(w/'challenge.bin').read_bytes()

need(len(challenge)==128,'challenge')
temp='C:\\Users\\Owner\\AppData\\Temp\\'
leaf=''.join(chr(65+n%26) for n in challenge[:8])
def cpu(key,x):
    bits=int(key[-2:])
    cpus=x['cpus']
    need(sorted((v['cpu-index'],v['apic']) for v in cpus)==[(0,0),(1,1)],'vCPU topology')
    code=(w/Path(key).name/'headers.log').read_text()
    ip=sum(int(re.search(k+r': (0x[0-9A-Fa-f]+)',code)[1],16) for k in ('AddressOfEntryPoint','ImageBase'))
    rows=read(key+'/cpu.json')['records']
    want={ip}
    if bits==32:
        blob=x['controls']
        from exports_check import checked
        want.update(checked(blob))
    need(all(r['cpl']==3 and int(r['ip'],16) in want and 'DPL=3 CS'+str(bits) in r['cs'] for r in rows),'guest entry mode')
    visits={hex(v):sum(int(r['ip'],16)==v for r in rows) for v in want}
    minima={address:1 for address in visits}
    if bits==32:
        required={'CreateDirectoryW':3,'GetTempPathW':1,'MoveFileW':3,'MoveFileExW':6,'CopyFileW':2}
        for index,(name,args,lib) in enumerate(blob['kernel_slots']):
            if name in required:minima[hex(0x40000000+index*16)]=required[name]
    def tracecheck(counts):
        need(all(counts.get(k,0)>=minimum for k,minimum in minima.items()),'missing user-mode entry '+repr(counts))
    tracecheck(visits)
    for k in minima:
        mutant=visits.copy()
        mutant[k]=minima[k]-1
        try:tracecheck(mutant)
        except ValueError:pass
        else:raise ValueError('accepted missing measurement')
    print(key,'CPL3 entry samples',visits)

def validate(key):
    x=read(key+'/observation.json')
    log=(w/key/'boot1.log').read_text()
    case=read(key+'/fixtures.json')['xfrqa']
    path='/Users/Owner/Downloads/xfrqa.exe'
    need(x['build']==stamp['build'] and 'ENGINE_OS_KERNEL_ENTRY build='+stamp['build'] in log,'build')
    need(x['runtime']==stamp['runtime'] and len(x['runtime'])==3,'runtime')
    need(x['proof']['source_sha256']==x['proof']['clone_sha256']==read('base.json')['disk'],'clone')
    need(not re.search(r'M8_PROCESS_FAULT|KERNEL_PANIC|QUARANTIN|0x0*45d\b|ERROR_IO_DEVICE|\b1117\b',log,re.I),'guest health')
    source=bytes(b^(i>>6) for i,b in enumerate((challenge*65)[:8307]))
    exp=[0]*128
    exp[:8]=[28,9,1,0,1,0,0,183]
    exp[16:32]=[1,0,1,0,1,0,1,0,1,0,0,80,0,183,0,2]
    exp[32:43]=[0,0,0,0,0,0,0,2,2,2,2]
    exp[44:53]=[0,183,0,50,1,0,0,2,0]
    sig=0
    for b in exp:sig=(131*sig+b)&0xffffff
    code=0x38000000|sig
    def check(log,x):
        need(f'M142_ROOT_EXIT pid=0x0000000000000009 code=0x{code:016x}' in log,'expected guest checksum')
        need(re.findall(r'M8_JOB_FAILED code=(0x[0-9a-f]+)',log)==[f'0x{code:016x}'],'only the deliberate checksum exit')
        stages=x['staged-samples']
        need([s['generation'] for s in stages]==sorted(set(s['generation'] for s in stages)),'generation order')
        hits={p for s in stages for p in s['files'] if p.endswith('/proof.bin')}
        need(len(hits)==1,'unique report')
        proof=next(iter(hits))
        root=proof.split('/.Engacer/Temp/')[0]
        temp=root+'/.Engacer/Temp/'+sha(b'/Users/Owner')[:32]+'/'
        need(proof==temp+'proof.bin' and root.startswith('/Applications/Windows/{'),'private profile')
        dirs={p for s in stages for p in s['files'] if p.endswith('.pending/Drive/Program Files/QATransfer')}
        need(len(dirs)==1,'private staging drive')
        app=next(iter(dirs))+'/'
        need(app.startswith(root+'/.Engacer/Setup/'),'private app root')
        def evidence(disk,full):
            hashes=disk['hashes']
            require={app+'direct.bin':challenge,app+'replace.bin':source[19:5319] if full else challenge,
              temp+'transferC.bin':source[17:6918],(app+'e.bin' if full else temp+'transferE.bin'):source[29:7269],(app+'f.bin' if full else temp+'transferF.bin'):source[31:6015]}
            for short,longname,payload in [('a','A',source),('b','B',source[3:7904]),('replace','D',source[19:5319])]:
                require[app+short+'.bin' if full else temp+'transfer'+longname+'.bin']=payload
            if full:require.update({app+'c.bin':source[17:6918],proof:struct.pack('<128I',*exp)})
            files={p for p in disk['files'] if p.startswith(app) or p.startswith(temp+'transfer') or p==proof}
            return files==set(require) and all(f in hashes and hashes[f]['size']==len(b) and hashes[f]['sha256']==sha(b) for f,b in require.items()) and (not full or bytes.fromhex(hashes[proof]['hex'])==require[proof])
        before=[s['generation'] for s in stages if evidence(s,False)]
        after=[s['generation'] for s in stages if evidence(s,True)]
        need(before and after and max(before)<min(after),'V6 before and after transfer')
        for s in (x['before'],x['boot1-end']):
            need(s['hashes'][path]['sha256']==case['sha256'],'unchanged caller')
            need(not any(f.startswith((app,temp)) for f in s['files']),'failed setup cleanup')
            for item,expected in [('/Users/QASecond/other.bin',challenge[::-1]),('/Users/Owner/AppData/secret.bin',challenge)]:
                need(s['hashes'][item]['sha256']==sha(expected),'unchanged denied fixture')
        return before,after,app,temp
    before,after,app,temp=check(log,x)
    import copy
    count=0
    for target in ['a.bin','b.bin','c.bin','replace.bin','direct.bin','transferA.bin','transferB.bin','transferC.bin','transferD.bin','transferE.bin','transferF.bin','proof.bin','e.bin','f.bin','delayed.bin','absent.bin']:
        mod=copy.deepcopy(x)
        for rec in mod['staged-samples']:
            if target in ('delayed.bin','absent.bin'):rec['files'].append(app+target)
            for f,obj in rec['hashes'].items():
                if f.endswith('/'+target):obj['sha256']=sha(b'')
        try:check(log,mod)
        except ValueError:count+=1
        else:raise ValueError('accepted false evidence '+target)
    try:check(log.replace(f'code=0x{code:016x}','code=0'),x)
    except ValueError:count+=1
    else:raise ValueError('accepted false checksum')
    cpu(key,x)
    print(key,'setup checksum',hex(code),count,'mutations rejected. Observed V6 before and after',before,after)
    print('Flags 2 and 3 succeeded. Flag 4 rejected with 50. No 1117 indication.')
for key in ('xfr32','xfr64'):validate(key)
