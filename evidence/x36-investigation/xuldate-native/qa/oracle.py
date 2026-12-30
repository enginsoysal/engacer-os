from pathlib import Path
import ctypes as c,json,struct
w=Path(__file__).parent
k=c.WinDLL('kernel32',use_last_error=True)
date=(2024,2,0,29,17,5,4,937)
def swap(y=2024,m=2,d=29,h=17,mi=5,s=4,ms=937):return (y,m,0,d,h,mi,s,ms)
tests=[(0,date,0,'dddd, MMMM d, yyyy'),(0,date,0,"ddd 'literal' dd/MM/yyyy"),(0,date,0,"yyyy 'year''s' MM-dd"),(0,date,0,'yy d M MMM'),(0,swap(2000),0,'yyyy-MM-dd ddd'),(0,swap(1900),0,'yyyy-MM-dd ddd'),(0,swap(2023),0,'yyyy/MM/dd'),(0,swap(2024,13),0,'MM'),(0,date,0,None),(0,date,2,None),(1,date,0,'HH:mm:ss tt'),(1,date,0,"h 'o''clock' m:s t"),(1,swap(h=0),0,'hh:mm:ss tt'),(1,swap(h=12),0,'hh:mm:ss tt'),(1,swap(h=23),0,'HH h tt'),(1,swap(h=24),0,'HH'),(1,swap(mi=60),0,'mm'),(1,date,0,None),(1,date,2,None),(1,date,8,None)]
data=[];rows=[]
for t,d,flags,fmt in tests:
 for inv in [0,1]:
  for wide in [0,1]:
   api='Get'+('Time' if t else 'Date')+'Format'+('Ex' if wide else 'A')
   f=getattr(k,api)
   f.restype=c.c_int
   loc=('' if inv else 'en-US') if wide else (127 if inv else 1033)
   a=(c.c_ushort*8)(*d)
   fmtp=(fmt if wide else fmt.encode()) if fmt else None
   def run(n):
    b=(c.c_ushort*96)() if wide else (c.c_ubyte*96)()
    c.memset(c.addressof(b),0xa7,c.sizeof(b))
    c.set_last_error(0)
    rc=f(loc,flags,a,fmtp,b if n else None,n,*([None] if wide and not t else []))
    err=c.get_last_error() if not rc else 0
    return [rc,err,list(b)[:rc]]
   size=run(0)
   actual=run(size[0] or 95)
   short=run(size[0]-1) if size[0]>1 else [0,0,[]]
   data.append([api,inv,d,flags,fmt,size,actual,short[:2]])
   rows.append('{%d,%d,%d,%d,{%s},%s,%s},'%(t,inv,wide,flags,','.join(map(str,d)),json.dumps(fmt) if fmt else '0','L'+json.dumps(fmt) if fmt else '0'))
(w/'cases.h').write_text('\n'.join(rows)+'\n')
(w/'expected.json').write_text(json.dumps(data))
print(len(rows))
for row in data[::4]:print(row[4],row[5][:2],''.join(chr(v) for v in row[6][2][:-1]),row[7])

