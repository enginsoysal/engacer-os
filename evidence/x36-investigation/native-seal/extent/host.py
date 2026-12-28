from pathlib import Path
import tempfile,hashlib,subprocess,re,json,sys
if not __debug__:raise RuntimeError('No -O')
w=Path(__file__).resolve().parent
repo=Path(sys.argv[1]).resolve()
ref=json.loads((w/'reference.json').read_bytes())
k=repo/'kernel/windows8'
src={}
def source(p):
    data=p.read_bytes()
    src[p.relative_to(repo).as_posix()]=hashlib.sha256(data).hexdigest()
    return data.decode().replace('\r\n','\n')
def host_api(f):
    code=source(k/f)
    code,n=re.subn(r'__asm__ volatile\("invlpg \(%0\)"::"r"\((page|va)\):"memory"\);',r'flush(\1);',code)
    assert n==1
    return code
api=source(k/'pe32_apis1410.inc')
ext=api[api.index(' private_space142 *space36=',api.index('static inline unsigned pe32_start1410')):api.index(' uint32_t teb[16]')]
constants='\n'.join(re.findall('(?m)^#define PE32_(?:BLOCKS22|ARENA22|STACK1410) .+$',api+source(k/'pe32_memory22.inc')))+'\n'
source(repo/'include/engine/winpe32_1410.h')
seal=host_api('pe32_seal36.inc')
protect=host_api('pe32_protect36.inc')
NX=1<<63
cases=[]
vectors=[]
def add(name,addr,owned=False,ok=False,mode=4,review=1,x86=1,ip=None,kind=21,width=1,pte=15,err=None,mask=None):
    if ip is None:ip=addr
    if mask is None:mask=3 if review else 0
    if err is None:err=5 if owned and review else 487
    successful=err==0
    initial=0x2000|(pte&7)|(NX if pte&8 else 0)
    post=0x2005 if ok else initial
    final={2:0x2005|NX,4:0x2007|NX,32:0x2005}[mode] if successful else post
    words=[len(cases),review,base,size,x86,ip,addr,kind,mode,width,pte,len(sections)]
    for r in sections: words.extend(r)
    vectors.append(' '.join(map(str,words)))
    expected=[len(cases),mask,int(ok),post,0,int(successful),err,4 if successful else 0xdeadbeef,0x1007|NX,final,0x3007|NX,int(ok)+int(successful)]
    cases.append(dict(name=tag+'/'+name,input=words[:12],expected=expected))
for tag,r in ref.items():
    base,size=r['base'],r['image']
    sections=[(int(i['rva'],16),i['size'],int(i['flags'],16)) for i in r['sections']]
    a=base+sections[0][0]
    entry=base+r['entry']
    data=base+sections[2][0]
    for label,addr in [('entry',entry),('first-code',a),('last-code',data-1)]:
        for mode in [2,4,32]:
            add(label+str(mode),addr,True,True,mode=mode)
    add('already-RX',entry,True,pte=5)
    add('not-reviewed',entry,True,review=0,mode=32,err=5)
    add('wrong-architecture',entry,True,x86=0)
    add('read-only-NX',entry,True,pte=13)
    add('unmapped',entry,True,pte=0)
    add('store-fault',entry,True,kind=7)
    add('pre-seal-write-protect',entry,True,kind=0)
    add('other-IP',entry,True,ip=a)
    add('stack',0x5ff00000-4096)
    add('arena',0x48000000,mode=2,err=0)
    add('outside-arena-block',0x48002000)
    add('DLL',0x18000000)
    add('headers',base)
    add('data-ro',data,mode=2,err=0)
    add('data-rx-refused',data,mode=32,err=5)
    add('span',data-1,True,True,width=2,err=487)
    add('end',base+size)
tag='interleaved'
sections=[(4096,4096,0x60000000),(8192,4096,0xc0000000),(12288,4096,0xe0000000)]
size=16384
add('packed-mask',base+12288,True,True,mask=2)
add('preceding-data',base+8192,mode=2,err=0,mask=2)
add('text',base+4096,mask=2)
with tempfile.TemporaryDirectory() as tmp:
    t=Path(tmp)
    for name,value in [('seal.inc',seal),('protect.inc',protect),('extent.inc',ext),('constants.h',constants)]:
        (t/name).write_text(value)
    subprocess.run(['clang','-I',repo/'include','-I',t,'-D_CRT_SECURE_NO_WARNINGS',w/'exercise.c','-o',t/'measure.exe'],cwd=t,check=True)
    lines=subprocess.check_output([t/'measure.exe'],input='\n'.join(vectors)+'\n',text=True).splitlines()
    assert len(lines)==len(cases)
    for c,line in zip(cases,lines):
        c['actual']=list(map(int,line.split()))
        assert c['actual']==c['expected'],c
obj=dict(source=src,items=cases)
if '--save' in sys.argv:(w/'measurements.json').write_text(json.dumps(obj,indent=2)+'\n')
else:assert obj==json.loads((w/'measurements.json').read_bytes())
print(len(cases),'functional cases matched; simulated PTE and output memory, no CPU execution of the installer.')

