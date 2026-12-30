from pathlib import Path
import ctypes as c,json,struct
w=Path(__file__).parent
k=c.WinDLL('kernel32',use_last_error=True)
T=c.c_ushort*8
class Z(c.Structure):
 _fields_=[('bias',c.c_int),('name',c.c_wchar*32),('sd',T),('sb',c.c_int),('dst',c.c_wchar*32),('dd',T),('db',c.c_int)]
class D(c.Structure):
 _fields_=Z._fields_+[('key',c.c_wchar*128),('ignore',c.c_ubyte)]
assert c.sizeof(Z)==172 and c.sizeof(D)==432
rows=[]
for mode in ['utc','fixed','unknown','relative','disabled']:
 d=D();d.name='Test';d.bias=-345
 if mode=='utc':d.key='UTC'
 if mode=='unknown':d.key='QA_Never_A_Zone_987'
 if mode in ('relative','disabled'):
  d.sd=T(0,11,0,1,2,0,0,0);d.dd=T(0,3,0,2,2,0,0,0);d.db=-60;d.dst='Other';d.bias=300
  d.ignore=int(mode=='disabled')
 for year in (2023,2024):
  tz=Z();c.set_last_error(0);ok=k.GetTimeZoneInformationForYear(year,c.byref(d),c.byref(tz))
  err=c.get_last_error() if not ok else 0
  print(mode,year,ok,err,tz.bias,list(tz.sd),list(tz.dd),tz.db,tz.name,tz.dst,bytes(tz)==bytes(d)[:172])
  row=[mode,year,ok,err,bytes(tz).hex()]
  if mode!='utc':tz=Z.from_buffer_copy(d)
  if mode in ['utc','relative','fixed']:
   x=T(2024,2,4,29,23,30,17,420)
   t=T();r=k.SystemTimeToTzSpecificLocalTime(c.byref(tz),c.byref(x),c.byref(t))
   row+=[r,list(t)]
  rows.append(row)
(w/'expected.json').write_text(json.dumps(rows))
