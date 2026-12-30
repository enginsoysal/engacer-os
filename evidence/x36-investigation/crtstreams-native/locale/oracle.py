from pathlib import Path
import ctypes as c,json
w=Path(__file__).parent
a=c.CDLL('ucrtbase')
def api(n,t,*params):
 f=getattr(a,n);f.restype=t;return f(*params)
assert api('setlocale',c.c_char_p,0,b'C')==b'C'
ct=api('__pctype_func',c.POINTER(c.c_ushort))
row=[ct[i] for i in range(-1,256)]
row.extend(api(n,c.c_uint) for n in ('___lc_codepage_func','___lc_collate_cp_func','___mb_cur_max_func'))
names=api('___lc_locale_name_func',c.POINTER(c.c_wchar_p))
row.extend(int(names[i] is None) for i in range(6))
class L(c.Structure):
 _fields_=[('s',c.c_char_p*10),('rules',c.c_ubyte*8),('ws',c.c_wchar_p*8)]
assert c.sizeof(L)==152
v=api('localeconv',c.POINTER(L)).contents
assert list(v.s)==[b'.']+[b'']*9 and list(v.ws)==['.']+['']*7
row.extend([int(s==b'.')+1 for s in v.s])
row.extend(list(v.rules))
row.extend([int(s=='.')+1 for s in v.ws])
for n in range(6):
 for name,t,arg,target in [('setlocale',c.c_char_p,b'C',b'C'),('_wsetlocale',c.c_wchar_p,'C','C')]:
  for s in (arg,None):
   assert api(name,t,n,s)==target
   row.append(1)
print(row[257:])
p=w/'expected.json'
if p.exists():assert row==json.loads(p.read_bytes())
else:p.write_text(json.dumps(row,indent=2))
