from pathlib import Path
w=Path(__file__).parent
src=(w/'verify.py').read_text(encoding='utf-8-sig')
exec(src.split('for k in [')[0])
validate('uip64')
key='uip32'
x=read(key+'/observation.json')
cpu(key,x)
log=(w/key/'boot1.log').read_text()
need(not re.search(r'M8_JOB_FAILED|M8_PROCESS_FAULT|KERNEL_PANIC|QUARANTIN|0x0*45d\b|ERROR_IO_DEVICE|\b1117\b',log,re.I),'guest health')
need(stamp['build']==x['build'] and 'ENGINE_OS_KERNEL_ENTRY build='+stamp['build'] in log,'build')
for stage in ['review-uipqa','install-uipqa','run','fresh']:
    need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')
for i,stage in enumerate(('run','fresh')):
    hashes=x[stage]['disk']['hashes']
    name='restart.bin' if i else 'report.bin'
    raw=(w/key/name).read_bytes()
    need(bytes.fromhex(hashes['/Users/Owner/Documents/'+name]['hex'])==raw,'disk bytes')
    try:one(32,raw,i)
    except ValueError as ex:
        need(str(ex).endswith('[(12, 127, 50)]'),'unexpected error '+str(ex))
        print('REJECTED',ex)
    else:raise ValueError('unexpected success')

