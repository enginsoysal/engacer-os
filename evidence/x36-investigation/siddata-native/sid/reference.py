from pathlib import Path
import ctypes as c,json,struct
w=Path(__file__).parent
seed=(w/'challenge.bin').read_bytes()
api=c.windll.advapi32
alloc=api.AllocateAndInitializeSid
release=api.FreeSid
release.restype=c.c_void_p
out=[]
for run in (0,1):
    for k in range(4):
        auth=[5,0xfedcba987654,0xffffffffffff,0x100000000][k]
        values=[list(struct.unpack_from('<8I',seed,32*run)),[0,2**32-1,0x80000000,seed[64+run]],[2**32-1]*15,[17]][k]
        raw=bytes((1,len(values)))+auth.to_bytes(6,'big')+b''.join(struct.pack('<I',p) for p in values)
        if k!=2:
            sid=c.c_void_p()
            assert alloc(raw[2:8],len(values),*(values+[0]*(8-len(values))),c.byref(sid))
            assert c.string_at(sid,len(raw))==raw
            assert not release(sid)
        assert api.IsValidSid(raw) and api.GetLengthSid(raw)==len(raw)
        txt=c.c_wchar_p()
        assert api.ConvertSidToStringSidW(raw,c.byref(txt))
        back=c.c_void_p()
        assert api.ConvertStringSidToSidW(txt,c.byref(back)) and c.string_at(back,len(raw))==raw
        assert api.EqualSid(raw,back)
        out.append(dict(raw=raw.hex(),text=txt.value))
        assert not c.windll.kernel32.LocalFree(txt)
        assert not c.windll.kernel32.LocalFree(back)
print(json.dumps(out,indent=2))


