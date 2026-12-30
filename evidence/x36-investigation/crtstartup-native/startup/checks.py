from pathlib import Path
import copy,struct,json,re,hashlib
w=Path(__file__).parent
def read(n):return json.loads((w/n).read_bytes())
def sha(b):return hashlib.sha256(b).hexdigest()
def need(c,msg):
 if not c:raise ValueError(msg)
docs='/Users/Owner/Documents/'
seed=(w/'challenge.bin').read_bytes()
expected=[0]*256
expected[:102]=[11,22]+[11*(1+(n&3)) for n in reversed(seed[:97])]+[44,44,33]
expected[128:166]=[0,0,0,0,0,0,2,0,2,0,99,0,0,0,100,0xffffffff,0xffffffff,0,0,102,102,0,0,0,0,1,1,1,22,22,1,1,0,1,1,1,1,1]
layout=read('layout.json')
need(layout['File']==[['vriqa.exe','Main']] and layout['Component']==[['Main','APPROOT']],'MSI component')
folder=next(d for d in layout['Directory'] if d[0]=='APPROOT')
need(folder[1]=='ProgramFiles64Folder' and folder[2]=='PosQA','Windows path')
target=('C:\\Program Files\\'+folder[2]+'\\'+layout['File'][0][0]).encode()
expected[192:224]=struct.unpack('<32I',target.ljust(128,b'\0'))
def compare(raw):
 actual=struct.unpack('<256I',raw)
 return [(i,e,n) for i,(e,n) in enumerate(zip(expected,actual)) if e!=n]
if __name__=='__main__':
 x=read('vri64/result/observation.json')
 raw=bytes.fromhex(x['run']['disk']['hashes'][docs+'report.bin']['hex'])
 print(raw[768:896].rstrip(b'\0'))
 print(compare(raw))
