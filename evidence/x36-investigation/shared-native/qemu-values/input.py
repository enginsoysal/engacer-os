from pathlib import Path
import struct,secrets,ctypes,json,platform
w=Path(__file__).parent
lo=-(2**31)
hi=2**31-1
cases=[(0,0,0),(1,2,0),(0,hi,7),(hi,hi,hi),(hi,hi,hi-1),(lo,1,1),(lo,0,-1),(lo,1,2),(lo,lo,lo),(hi,hi,lo),(hi,2,3),(hi,2,-3),(65537,65537,65536),(-42,2,5)]
cases.extend((a,b,c) for a in [-3,-1,1,3] for b in [-1,1] for c in [-3,-2,2,3])
while len(cases)<256:
 cases.append(tuple(lo+secrets.randbits(32) for i in range(3)))
blob=b''.join(struct.pack('<iii',*x) for x in cases)+secrets.token_bytes(8193+secrets.randbelow(60000))
(w/'challenge.bin').write_bytes(blob)
native=ctypes.WinDLL('kernel32').MulDiv
native.argtypes=[ctypes.c_int]*3
native.restype=ctypes.c_int
answers=[native(*t) for t in cases]
(w/'reference.json').write_text(json.dumps(dict(system=platform.version(),inputBytes=len(blob),muldiv=answers),indent=2))
print('bytes',len(blob),'first results',answers[:14])

