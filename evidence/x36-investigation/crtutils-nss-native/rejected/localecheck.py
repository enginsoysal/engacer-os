from pathlib import Path
w=Path(__file__).parent
import ctypes as c,json
u=c.CDLL('ucrtbase');u.setlocale.restype=c.c_char_p
checks=[]
for mode in (None,b'C'):
    label=u.setlocale(2,mode)
    vals=[[u.isalpha(i),u.isalnum(i),u.toupper(i)] for i in range(-1,256)]
    checks.append(dict(label=label.decode(),rows=vals))
    print(label,vals[66],vals[98],vals[49])
p=w/'locales.json'
if not p.exists():p.write_text(json.dumps(checks))
else:assert checks==json.loads(p.read_bytes())
