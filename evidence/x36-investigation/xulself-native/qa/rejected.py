import runpy
from checks import *
raw=bytes.fromhex(read('vri64/observation.json')['run']['disk']['hashes']['/Users/Owner/Documents/report.bin']['hex'])
words=struct.unpack('<512I',raw)
try:runpy.run_path(str(w/'precheck.py'))
except ValueError as ex:
 need(str(ex)=='memory snapshots','rejection cause')
 tb=ex.__traceback__
 while tb.tb_next:
    if 'diff' in tb.tb_frame.f_locals:diff=tb.tb_frame.f_locals['diff']
    tb=tb.tb_next
 need(diff==[(80,words[1],words[1]+4096),(86,12288,8192),(176,words[1],words[1]+8192),(182,12288,4096)],'different mismatch')
else:raise ValueError('initial expectation was not rejected')
