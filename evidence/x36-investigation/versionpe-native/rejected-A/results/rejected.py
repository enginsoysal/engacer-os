from pathlib import Path
w=Path(__file__).parent
exec((w/'verify.py').read_text(encoding='utf-8-sig').split("for k in ['vri32','vri64']")[0])
before=oracle
def observed(bits,pid,fresh):
    expected=before(bits,pid,fresh)
    if bits==32:expected[4]=5
    else:expected[6:9]=[0,126,0]
    return expected
for key in ('vri32','vri64'):
    for idx,reportname in enumerate(('report.bin','restart.bin')):
        raw=(w/key/reportname).read_bytes()
        try:one(int(key[-2:]),raw,idx)
        except ValueError as ex:need('field expected actual' in str(ex),'not an exact path failure')
        else:raise ValueError('accepted path mismatch')
    oracle=observed
    validate(key)
    oracle=before
    print(key,'rejection reproduced for both reports')
