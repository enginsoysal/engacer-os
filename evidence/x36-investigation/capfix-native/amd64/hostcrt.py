from pathlib import Path
import ctypes as c,json
api=c.CDLL('ucrtbase')
api._errno.restype=c.POINTER(c.c_int)
api.atol.argtypes=[c.c_char_p]
api.atol.restype=c.c_long
result=[]
for s in ('  -65x',' +099','2147483647','-2147483648','2147483648','-2147483649','18999119988109988881363','-18446744073709551616','go','+'):
 err=api._errno()
 err[0]=0
 v=api.atol(s.encode('ascii'))
 result.append([s,v,err[0]])
print(result)
p=Path(__file__).parent/'hostcrt.json'
if p.exists():assert result==json.loads(p.read_bytes())
else:p.write_text(json.dumps(result,indent=2))

