from pathlib import Path
w=Path(__file__).parent
src=(w/'verify.py').read_text(encoding='utf-8-sig')
exec(src.split('for k in [')[0])
for key in ('ini32','ini64'):
    bits=int(key[-2:])
    x=read(key+'/observation.json')
    cpu(key,x)
    log=(w/key/'boot1.log').read_text()
    need(not re.search(r'M8_JOB_FAILED|M8_PROCESS_FAULT|KERNEL_PANIC|QUARANTIN|0x0*45d\b|ERROR_IO_DEVICE|\b1117\b',log,re.I),'guest health')
    need(stamp['build']==x['build'] and 'ENGINE_OS_KERNEL_ENTRY build='+stamp['build'] in log,'build')
    for stage in ['review-iniqa','install-iniqa','run','fresh']:
        need('1117' not in x[stage]['worker']+x[stage]['app']['notice'],'1117')
    for i,stage in enumerate(('run','fresh')):
        hashes=x[stage]['disk']['hashes']
        audit(stage,hashes)
        name='restart.bin' if i else 'report.bin'
        raw=(w/key/name).read_bytes()
        need(bytes.fromhex(hashes['/Users/Owner/Documents/'+name]['hex'])==raw,'disk bytes')
        try:one(bits,raw,i)
        except ValueError as ex:
            need(str(ex).endswith('[(292, 0, 1102512128), (323, 1102512128, 1102528951)]'),'unexpected error '+str(ex))
            print('REJECTED',ex)
        else:raise ValueError('unexpected success')
        for idx,want in [(8,'First'),(9,'Co')]:
            offset=(32+idx*32)*4
            need(raw[offset:offset+10+len(want)*2]==struct.pack('<IH',len(want),0x41b7)+want.encode('utf-16le')+b'\0\0\xb7\x41','missing second NUL')

