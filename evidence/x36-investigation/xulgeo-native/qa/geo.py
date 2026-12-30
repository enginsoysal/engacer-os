from pathlib import Path
import ctypes as c,json,sys
w=Path(__file__).parent
api=c.WinDLL('kernel32',use_last_error=True).GetGeoInfoW
b=c.create_unicode_buffer(128)
def check(g,x):
 length=api(g,x,None,0,1033)
 c.set_last_error(0)
 small=api(g,x,b,length-1,1033);err=c.get_last_error()
 written=api(g,x,b,length,1033)
 assert written==length==len(b.value)+1 and 1<length<24 and not small and err==122
 return [g,x,b.value,length,small,err]
rows=[check(g,k)for g in (21,39,84,94,122,176,235,242,244)for k in (4,5,8,12,14,15)]
p=w/'reference-geo.json'
if p.exists():assert rows==json.loads(p.read_bytes())
else:p.write_text(json.dumps(rows,indent=2))
print(len(rows),ascii(rows[38]))
