from pathlib import Path
import ctypes as c,json
w=Path(__file__).parent
adv=c.WinDLL('advapi32',use_last_error=True)
seed=(w/'challenge.bin').read_bytes()
kinds=[*range(21),*range(22,38),*range(65,72),79,81,84]
ref={}
def mk(kind):
 p=(c.c_ubyte*32)(*([165]*32))
 size=c.c_ulong(0)
 c.set_last_error(0)
 assert not adv.CreateWellKnownSid(kind,None,None,c.byref(size)) and c.get_last_error()==122
 length=size.value
 assert length<=16
 size.value-=1
 assert not adv.CreateWellKnownSid(kind,None,p,c.byref(size)) and c.get_last_error()==122 and size.value==length and all(b==165 for b in p)
 assert adv.CreateWellKnownSid(kind,None,p,c.byref(size))
 return p,length
for kind in kinds:
 try:p,n=mk(kind)
 except AssertionError:
    print('Host unsupported',kind,c.get_last_error())
    raise
 ref[str(kind)]=bytes(p[:n]).hex()
everyone=mk(1)[0]
local=mk(2)[0]
acl=(c.c_ubyte*64)(*([165]*64))
assert adv.InitializeAcl(acl,48,2)
assert adv.AddAccessAllowedAce(acl,2,int.from_bytes(seed[:2],'little'),everyone)
assert adv.AddAccessAllowedAce(acl,2,int.from_bytes(seed[2:4],'little'),local)
assert not adv.AddAccessAllowedAce(acl,2,1,everyone)
print('Host full ACL error',c.get_last_error())
sd=(c.c_ubyte*40)()
assert adv.InitializeSecurityDescriptor(sd,1)
assert adv.SetSecurityDescriptorOwner(sd,everyone,1)
assert adv.SetSecurityDescriptorGroup(sd,local,0)
assert adv.SetSecurityDescriptorDacl(sd,1,acl,1)
print(bytes(sd[:4]).hex())
for name,val in [('expected.json',json.dumps(dict(kinds=ref,acl=bytes(acl).hex(),descriptor=bytes(sd[:4]).hex()),indent=2)),('cases.inc',','.join(map(str,kinds))),('seed.h',','.join(map(str,seed)))]:
 p=w/name
 if p.exists():assert p.read_text()==val
 else:p.write_text(val)
print(len(kinds))

