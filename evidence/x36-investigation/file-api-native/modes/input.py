from pathlib import Path
import struct,secrets,json
w=Path(__file__).parent
token='QA-'+secrets.token_hex(4)
doc='C:\\Users\\Owner\\Documents\\'
paths=[token+'-'+a+'-\u0130\u00e7-\u6587-\U0001f680.bin' for a in ('oem-A','oem-W','ansi-A','ansi-W')]
bad=[doc+token+'-bad-'+str(i)+'-' for i in range(4)]
def narrow(b):return '"'+''.join('\\x%02x'%i for i in b)+'"'
def wide(s):return 'L"'+''.join('\\x%04x'%j[0] for j in struct.iter_unpack('<H',s.encode('utf-16le')))+'"'
text='static const char *narrow[]={'+','.join(narrow((doc+p).encode()) for p in paths)+'};\n'
text+='static const W *wide[]={'+','.join(wide(doc+p) for p in paths)+'};\n'
badbytes=[s.encode()+([b'\xc0\xaf',b'\xe2\x82'][n%2]) for n,s in enumerate(bad)]
text+='static const char *invalid_names[]={'+','.join(map(narrow,badbytes))+'};\n'
(w/'names.h').write_text(text)
(w/'names.json').write_text(json.dumps(dict(prefix=token,paths=paths,invalid=[s.hex() for s in badbytes]),indent=2))
(w/'challenge.bin').write_bytes(secrets.token_bytes(128))
