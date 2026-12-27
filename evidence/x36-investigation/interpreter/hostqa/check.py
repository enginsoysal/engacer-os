"""Independent X36.2 host observation. Requires Python 3, pefile, git,
clang for Windows, 7z. Run:
python -B check.py PATH/TO/trial.py LIBX86EMU FIREFOX.MSI Binary.WrappedExe probe.log [7z]
Uses the trial's isolated interpreter. No native launch or import forwarding.
"""
from pathlib import Path
import copy, hashlib, importlib.util, json, struct, subprocess as sp, sys, tempfile
sys.dont_write_bytecode=True
trialfile,src,msi,helper,evidence=map(lambda s:Path(s).resolve(),sys.argv[1:6])
seven=sys.argv[6] if len(sys.argv)>6 else "7z"
pin="ce81129c57fdfbf690bebc210a8db97d926cc5e7"
msihash="6dc28633cbd77cb1d044f339185cd467dda39397e4bcca942bfb0ddb2360c681"
helperhash="a33f62ee551ff8308edee0eb4078a14e3190d6da230c735317b1f390662c1816"
def require(ok,where):
    if not ok: raise ValueError(where)
def sha(b):return hashlib.sha256(b).hexdigest()
def git(*args):
    return sp.check_output(['git',*args],cwd=src,text=True).strip()
def reject(label,fn):
    try:fn()
    except ValueError:
        print("rejected",label)
        return
    raise AssertionError(label)
def pin_input(data):
    require(sha(data)==helperhash,"wrong helper")
require(git("rev-parse","HEAD")==pin,"revision")
tracked=set(git("ls-files","include","*.c").splitlines())
actual={p.relative_to(src).as_posix() for p in list(src.glob("*.c"))+list((src/"include").rglob("*")) if p.is_file()}
require(actual=={n for n in tracked if n.startswith('include/') or '/' not in n},"source list")
require(not git("diff","--name-only","HEAD","--","include","*.c"),"tracked changes")
print("emulator",pin)
for f in [trialfile,trialfile.with_name('probe.c')]:print(f.name,sha(f.read_bytes()))
require(sha(msi.read_bytes())==msihash,"MSI digest")
vendor=sp.check_output([seven,"x","-so",msi,"Binary.WrappedExe"])
pin_input(vendor)
require(vendor==helper.read_bytes(),"extracted helper mismatch")
print("MSI",msihash)
print("Binary.WrappedExe",len(vendor),sha(vendor))
reject("unrelated fixture",lambda:pin_input(b"unrelated example"))
reject("truncated fixture",lambda:pin_input(vendor[:-1]))
spec=importlib.util.spec_from_file_location('trial',trialfile)
trial=importlib.util.module_from_spec(spec);spec.loader.exec_module(trial)
payload,names=trial.load(helper)

# Independent import lookup from the pinned PE file, without pefile.
def u16(b,i):return struct.unpack_from("<H",b,i)[0]
def u32(b,i):return struct.unpack_from("<I",b,i)[0]
pe=u32(vendor,60)
opt=pe+24
require(vendor[pe:pe+4]==b'PE\0\0' and u16(vendor,pe+4)==332 and u16(vendor,opt)==267,"PE32")
base=u32(vendor,opt+28)
size=u32(vendor,opt+56)
def off(rva):
    for i in range(u16(vendor,pe+6)):
        section=opt+u16(vendor,pe+20)+40*i
        delta=rva-u32(vendor,section+12)
        if 0<=delta<u32(vendor,section+16):
            return u32(vendor,section+20)+delta
    raise ValueError("unmapped raw address")
def string(rva):
    i=off(rva);return vendor[i:vendor.index(b'\0',i)].decode("ascii")
desc=off(u32(vendor,opt+104))
imports={}
while u32(vendor,desc+12):
    lib=string(u32(vendor,desc+12))
    slot=u32(vendor,desc+16)
    table=off(u32(vendor,desc) or slot)
    while u32(vendor,table):
        value=u32(vendor,table)
        fn='#'+str(value&65535) if value>>31 else string(value+2)
        imports[slot]=lib+'!'+fn
        table+=4;slot+=4
    desc+=20
require(struct.unpack_from('<IIII',payload)==(base,size,u32(vendor,opt+16),len(imports)),"layout")
def gates_for(blob):
    result={u32(blob,16+rva):name for rva,name in imports.items()}
    require(len(result)==len(imports) and set(result)==set(range(0x70000000,0x70000000+16*len(imports),16)),"IAT slots")
    return result
gates=gates_for(payload)
require([gates[pc] for pc in sorted(gates)]==names,"import labels")
print("image",size,"imports",len(gates),"payload",sha(payload))
with tempfile.TemporaryDirectory() as tmp:
    d=Path(tmp)
    trial.compile_probe(src,d)
    run=trial.trial(d/'probe.exe',payload,names)
    # Independent instrumented copy of our own probe. The vendor helper and
    # upstream checkout stay unchanged. Read actual EIP at stop, not its index.
    original=trialfile.with_name('probe.c').read_text()
    anchor=' x86emu_done(emu);'
    require(original.count(anchor)==1,'probe layout')
    observed=original.replace(anchor,r' fprintf(stderr,"%u\n",(unsigned)emu->x86.R_EIP);'+anchor)
    probe=d/'observe.c'
    files=sorted(d.glob('*.c'))
    probe.write_text(observed)
    witness=d/'observe.exe'
    sp.run(['clang','-D_CRT_SECURE_NO_WARNINGS','-O1','-I.',probe,*files,'-o',witness],cwd=d,check=True)
    r=sp.run([witness],input=payload,capture_output=True,timeout=25,check=True)
    stop,index,engine,steps,reads,writes=map(int,r.stdout.split())
    pc=int(r.stderr.strip())
    require(stop==1 and engine==8 and 0<steps<50000000 and reads>0 and writes>0,"not an observed import stop")
    require(pc in gates and pc==0x70000000+16*index,"IP and gate disagree")
    expected=dict(stop=stop,first_import=gates[pc],engine=engine,steps=steps,reads=reads,writes=writes)
    require(expected==run,"instrumented result differs")
    print("first import EIP",hex(pc),"index",index,json.dumps(expected,sort_keys=True))
    for label,invalid,code in [('short header',b'',10),('invalid size',struct.pack('<IIII',base,0,0,0),11),('missing permissions',payload[:-1],12)]:
        bad=sp.run([witness],input=invalid,capture_output=True,timeout=5)
        require(bad.returncode==code and not bad.stdout and not bad.stderr,label)
        print('rejected',label,code)
def check(log):
    require(log==dict(sha256=helperhash,observation=expected),"evidence mismatch")
supplied=json.loads(evidence.read_text(encoding="utf-8-sig"))
check(supplied)
for key in ["sha256","first_import","engine","stop","steps","reads","writes"]:
    altered=copy.deepcopy(supplied)
    if key=="sha256":altered[key]="0"*64
    elif key=="first_import":altered["observation"][key]="Different!Name"
    else:altered["observation"][key]+=1
    reject(key,lambda:check(altered))
print("Matched supplied evidence. 12 negative controls. First import reached only. No API execution, guest boot or installation.")
