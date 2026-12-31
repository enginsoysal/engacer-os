from checks import *
import runpy
x=read('vri64/observation.json')
need(x['uart']==dict(device='isa-serial,index=1,iobase=0x2f8,irq=3,chardev=qacom',out='1b5b324a1b5b30313b303148'),'unanticipated UART result')
raw=bytes.fromhex(x['run']['disk']['hashes']['/Users/Owner/Documents/report.bin']['hex'])
need(sha(raw)=='aa03c7542af17e4e994f8afefe539815dd85ba312ed3111f5b72e85628ba1a66' and struct.unpack_from('<4I',raw,88)==(1,12,1,0),'original guest report')
try:runpy.run_path(str(w/'verify.py'))
except ValueError as ex:need(str(ex)=='host exchange','wrong rejection')
else:raise ValueError('accepted missing reply')
print('Rejected. The receiver consumed a firmware terminal escape sequence as the request. No reply was sent. No marker for 1117.')
