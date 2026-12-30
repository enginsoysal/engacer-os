from pathlib import Path
import ctypes as c,json
w=Path(__file__).parent
a=c.CDLL('ucrtbase')
def api(n,t,*params):
 f=getattr(a,n);f.restype=t;return f(*params)
assert api('setlocale',c.c_char_p,0,b'C')==b'C'
cases=json.loads((w/'cases.json').read_bytes())
rows=[]
for wide in [False,True]:
 pre='_W_' if wide else '_'
 ptr=c.c_wchar_p if wide else c.c_char_p
 for name in ['Getdays','Getmonths']:
    s=api(pre+name,ptr)
    rows.append(s if wide else s.decode('ascii'))
memo=[api('_Gettnames',c.c_void_p),api('_W_Gettnames',c.c_void_p)]
for i,time in enumerate(cases['dates']):
 t=(c.c_int*9)(*time)
 for wide in [False,True]:
    out=(c.create_unicode_buffer if wide else c.create_string_buffer)(192)
    fmt=cases['fmt']
    n=api('_Wcsftime' if wide else '_Strftime',c.c_size_t,out,c.c_size_t(192),fmt if wide else fmt.encode(),t,c.c_void_p(memo[int(wide)] if i%2 else 0))
    assert n==len(out.value) and 80<n<192
    rows.append(out.value if wide else out.value.decode('ascii'))
for i in range(0,len(rows),2):print(i,rows[i])
p=w/'expected.json'
if p.exists():assert rows==json.loads(p.read_bytes())
else:p.write_text(json.dumps(rows,indent=2))
