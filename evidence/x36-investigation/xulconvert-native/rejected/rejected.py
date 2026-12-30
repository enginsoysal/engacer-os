from checks import *
x=read('vri64/observation.json')
log=(w/'vri64/boot1.log').read_text()
native=read('native.json')
case=read('vri64/fixtures.json')['vriqa']
need(case['sha256']=='2cb5481063bdedb16f268161b72cb219cda913437834c7df4aac99ef4ee6b62a','MSI identity')
cpu=read('vri64/cpu.json')['records']
seed=(w/'challenge.bin').read_bytes()
docs='/Users/Owner/Documents/'
def validate(x,log,cpu,verbose=False):
 text=(w/'vri64/vriqa.exe.txt').read_text()
 expected={'convert':'_i64toa _ui64toa _wtoi atof mbsrtowcs strtoll strtoull wcstol','string':'_strnicmp _wcsicmp _wcslwr isprint iswdigit strncpy_s towupper','utility':'div imaxdiv lldiv'}
 for dll,names in expected.items():
    block=re.search(r'Name: api-ms-win-crt-'+dll+r'-l1-1-0.dll\n([^}]+)',text)
    need(block and sorted(re.findall('Symbol: ([^ ]+) ',block[1]))==sorted(names.split()),'static imports '+dll)
 need(native['source']=='23cec269a61d6c2976c3f4e9e3e24681a8b84cc4' and x['build']==native['build'] and 'M7_DESKTOP_READY build='+x['build'] in log,'build')
 need(x['runtime']==native['runtime'] and x['proof']['source_sha256']==x['proof']['clone_sha256']==read('base.json')['disk'],'baseline')
 need(not re.search(r'M8_PROCESS_FAULT|KERNEL_PANIC|QUARANTIN|0x0*45d\b|ERROR_IO_DEVICE|\b1117\b|M8_JOB_FAILED',log,re.I),'guest health')
 need(len(cpu)>=1 and all(row['cpl']==3 and row['ip']=='0x140001000' and 'DPL=3 CS64' in row['cs'] for row in cpu),'guest-mode entry')
 root='/Applications/Windows/'+case['product']+'/'
 need(x['before']['hashes']['/Users/Owner/Downloads/vriqa.msi']['sha256']==case['sha256'],'MSI')
 need(docs+'report.bin' not in x['before']['files'],'prior report')
 for disk in (x['install-vriqa']['disk'],x['boot1-end']):
    need(root+'product.bin' in disk['hashes'],'registration')
    for f,digest in case['files'].items():need(disk['hashes'][root+f]['sha256']==digest,'changed fixture')
 run=x['run']
 need('PE source path: '+root+'vriqa.exe' in run['worker'] and 'M142_ROOT_EXIT pid=0x000000000000000a code=0x0000000000000000' in log[run['start']:run['end']],'execution')
 need(sha(seed)==read('vri64/fixtures.json')['challenge'] and list(map(int,(w/'seed.h').read_text().split(',')))==list(seed),'seed')
 need(docs+'restart.bin' not in x['before']['files'],'prior data file')
 def payload(name):
    p=docs+name+'.bin'
    obj=run['disk']['hashes'][p]
    raw=bytes.fromhex(obj['hex'])
    need(obj==x['boot1-end']['hashes'][p] and sha(raw)==obj['sha256'] and len(raw)==obj['size'],'disk integrity')
    return raw
 raw=payload('report')
 return raw
def compare(raw):
 rows,expected=read('expected.json')
 measured=struct.unpack('<4151Q',raw)
 need(len(rows)==825 and len(expected)==len(measured),'samples')
 bad=[]
 for j,(name,at) in enumerate(rows):
    end=rows[j+1][1] if j<len(rows)-1 else len(expected)
    for k in range(at,end):
        if measured[k]!=expected[k]:bad.append((name,j,k-at,measured[k],expected[k]))
 return bad
def gate(q,t,f,verbose=False):
 bad=compare(validate(q,t,f))
 if verbose:print('differences',len(bad),bad[:16])
 need(bad==[('atof', 461, 1, 34, 0), ('atof', 472, 1, 34, 0), ('strncpy_s', 788, 2, 11916938033173472677, 7881712767049508261), ('strncpy_s', 792, 2, 11916938033173472677, 7881712767049508261)],'unexpected differences')
gate(x,log,cpu,True)
positions=[r[1] for r in read('expected.json')[0]]
for i in range(len(positions)+3):
 q=copy.deepcopy(x);t=log;f=cpu
 if i<len(positions):
    path=docs+'report.bin'
    obj=q['run']['disk']['hashes'][path]
    raw=bytearray.fromhex(obj['hex'])
    raw[8*positions[i]]^=1
    obj['hex']=raw.hex();obj['sha256']=sha(raw)
    q['boot1-end']['hashes'][path]=obj
 elif i==len(positions):q['runtime']={}
 elif i==len(positions)+1:t+=' ERROR_IO_DEVICE 1117'
 else:f=[]
 try:gate(q,t,f)
 except ValueError:continue
 raise ValueError(f'accepted mutation {i}')
print('18 imports, 825 rows and',i+1,'mutations rejected. No marker for 1117.')

import subprocess,sys
run=subprocess.run([sys.executable,'-B',w/'verify.py'],capture_output=True)
need(run.returncode!=0 and b'ValueError: conversion differences' in run.stderr,'strict verification unexpectedly passed')
