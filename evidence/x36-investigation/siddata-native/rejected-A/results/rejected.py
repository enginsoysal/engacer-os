from pathlib import Path
w=Path(__file__).parent
source=(w/'verify.py').read_text(encoding="utf-8-sig")
exec(source.split("for k in ['sdv32','sdv64']")[0])
strict=one
def one(bits,raw,fresh):
    import struct
    got=list(struct.unpack('<640I',raw))
    expected=oracle(bits,got[1],fresh)
    for k in (1,2):
        i=64+k*144+40
        text=windows[fresh*4+k]['text']
        altered=''.join(c.lower() if c in 'ABCDEF' else c for c in text)
        expected[i:i+96]=struct.unpack('<96I',altered.encode('utf-16le').ljust(384,b'\0'))
    need(got==expected,'unexpected content beyond lowercase hexadecimal deviation')
    need(got[1],'pid')
    return got[1]
for key in ('sdv32','sdv64'):
    for idx,reportname in enumerate(('report.bin','restart.bin')):
        raw=(w/key/reportname).read_bytes()
        try:strict(int(key[-2:]),raw,idx)
        except ValueError as ex:need('field expected actual' in str(ex),'not an exact SID text failure')
        else:raise ValueError('accepted lowercase text')
    validate(key)
    print(key,'rejection reproduced for both reports')
