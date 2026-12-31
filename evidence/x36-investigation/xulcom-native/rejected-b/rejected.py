from checks import *
import runpy
x=read('vri64/observation.json')
need(x['uart']['complete_ns']==x['uart']['sent_ns'] and 'eof' not in x['uart'],'timing or termination')
raw=bytes.fromhex(x['run']['disk']['hashes']['/Users/Owner/Documents/report.bin']['hex'])
need(sha(raw)=='3d1206fc9f3ef0c9ab8b7cdbe32d26d463123e9ea0789c0992c11e12f02b67e1','original guest report')
try:runpy.run_path(str(w/'verify.py'))
except ValueError as ex:need(str(ex)=='one request then one reply','wrong rejection')
else:raise ValueError('accepted undetermined timing and termination')
print('Rejected. Host return timestamps coincide and explicit termination was not captured. No marker for 1117.')
