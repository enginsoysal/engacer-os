"""Refuse embedded PE and compound files in X36 public measurement kits."""
from pathlib import Path
import base64,re,sys

def payload(data):
    magic=(b'MZ',bytes.fromhex('d0cf11e0a1b11ae1'))
    if data.startswith(magic):return True
    if b'\x00' in data:return False
    for run in re.finditer(rb'[A-Za-z0-9+/=]+',data):
        block=run.group()
        if len(block)<1024:continue
        if block[:16].lower().startswith((b'4d5a',b'd0cf11e0a1b11ae1')):return True
        if block.startswith((b'TV',b'0M8R')):
            try:
                if base64.b64decode(block[:24],validate=True).startswith(magic):return True
            except ValueError:pass
    return False

if __name__=='__main__':
    tested=0
    for start in (b'MZ',bytes.fromhex('d0cf11e0a1b11ae1')):
        sample=start+bytes(range(256))*6
        for data in (sample,b'{"body":"'+sample.hex().encode()+b'"}',base64.b64encode(sample)):
            if not payload(data):raise ValueError('missed positive control')
            tested+=1
    if payload(b'{"sha256":"' + b'4d5a'*16 + b'"}'):raise ValueError('digest')
    for root in sys.argv[1:]:
        files=0
        for f in Path(root).rglob('*'):
            if not f.is_file():continue
            if payload(f.read_bytes()):raise ValueError(f)
            files+=1
        if not files:raise ValueError(root)
        print(files,'files checked;',tested,'positive controls rejected')
