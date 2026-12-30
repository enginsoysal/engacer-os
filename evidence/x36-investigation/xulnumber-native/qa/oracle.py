from pathlib import Path
import ctypes as c,json
w=Path(__file__).parent
k=c.WinDLL('kernel32',use_last_error=True)
class NF(c.Structure):
 _fields_=[('digits',c.c_uint),('zero',c.c_uint),('group',c.c_uint),('decimal',c.c_wchar_p),('thousand',c.c_wchar_p),('neg',c.c_uint)]
class CF(c.Structure):
 _fields_=NF._fields_+[('pos',c.c_uint),('symbol',c.c_wchar_p)]
assert c.sizeof(NF)==40 and c.sizeof(CF)==48
tests=[]
for num in ['0','12345678.005','-9876543.994','-0.004','-0.005','999999.999','.75','-','1.2.3','1,234','1e2','+5','-0.000','-1.999','0.0049','0.0050']:
 tests.append((num,None))
for grp in [3,32,30,0]:
 for i,num in enumerate(['123456789012.345','-123456789012.345','-0.001','-999999.9999','0.50']):
  tests.append((num,[2 if i!=4 else 0,int(i%3==0),grp,(grp+i)%5,(i+2)%4]))
data=[];rows=[]
for num,opt in tests:
 for inv in [0,1]:
  for money in [0,1]:
   api='GetCurrencyFormatEx' if money else 'GetNumberFormatEx'
   f=getattr(k,api)
   f.restype=c.c_int
   loc='' if inv else 'en-US'
   cfg=None
   if opt:
    d,z,g,neg,pos=opt
    values=[d,z,g,'·','\u202f',neg]
    cfg=CF(*values,pos,'€') if money else NF(*values)
   def run(n):
    b=(c.c_ushort*96)()
    c.memset(c.addressof(b),0xa7,c.sizeof(b))
    c.set_last_error(0)
    rc=f(loc,0,num,c.byref(cfg) if cfg else None,b if n else None,n)
    err=c.get_last_error() if not rc else 0
    return [rc,err,list(b)[:rc]]
   size=run(0)
   actual=run(size[0] or 95)
   short=run(size[0]-1) if size[0]>1 else [0,0,[]]
   data.append([api,inv,num,opt,'custom' if opt else 'default',size,actual,short[:2]])
   rows.append('{%d,%d,L"%s",%d,%s},'%(money,inv,num,int(opt!=None),','.join(map(str,opt or [0]*5))))
(w/'cases.h').write_text('\n'.join(rows)+'\n')
(w/'expected.json').write_text(json.dumps(data))
print(len(rows))
for row in data[::4]:print(row[2],row[5][:2],ascii(''.join(chr(v) for v in row[6][2][:-1])))

