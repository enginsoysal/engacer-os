from pathlib import Path
w=Path(__file__).parent
import json
g=0xbdea0fe1
bad=0x80070057
no=0x80070032
def dpi(code):return [code,g,g if code else 96,g if code else 96,g]
def scale(code):return [code,g,g if code else 100,g]
success=dpi(0)+scale(0)
r=[1280,800,1,1,1,1,40,0,0,1280,800,0,0,1280,740,1,1,1280,800,96,96,1]
r+=success+dpi(no)*2+dpi(bad)*5+scale(bad)+[bad,g,100,g]*2+success
print(len(r))
out=w/'expected.json'
if out.exists():assert r==json.loads(out.read_text())
else:out.write_text(json.dumps(r))


