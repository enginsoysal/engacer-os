from hashlib import sha256
from struct import unpack,unpack_from
assert B+R not in classified and A+R in classified
assert {k:v for k,v in classified.items() if k!=A+R}==initial
record=(out/'classified-alpha.bin').read_bytes()
generation,owner,name,machine,*parts=unpack('<Q65s3x96s6I4x',record)
authority=sha256(b'/Users/Owner\0'+data['alpha']['guid'].encode()+b'\0'+struct.pack('<Q',generation)).hexdigest()
assert owner.rstrip(b'\0').decode()==authority and generation>0
assert name.rstrip(b'\0').decode()==leaf and machine==0x8664 and parts==[0xffffffff,0,0,0,126]
def ask(label):
    assert focus(A,label+'-selected')
    baseline=files.entries(g)
    console=review(g,p)
    (out/(label+'-review.txt')).write_text(console,encoding='utf8')
    p.desktop(12001,True)
    p.drain()
    shot(g,out,label+'-confirmation')
    after=files.entries(g)
    delta={k:[baseline.get(k),after.get(k)] for k in set(after)|set(baseline) if baseline.get(k)!=after.get(k)}
    print('picker changes',delta,flush=True)
    save(out/(label+'-picker-changes.json'),delta)
    assert not any(k.startswith((apps,'/Data/Windows/',down+'/')) for k in delta)
    controls=files.controls(g)
    assert all(any(row[5]==cmd for row in controls) for cmd in (12003,12004))
    addr,n=ui.symbol('apps',installed=True)
    slot=desktop.f.model(g)[0]
    assert n==8*10208 and 0<=slot<8
    header=ui.memory(g,addr+slot*10208,620)
    (out/(label+'-review.bin')).write_bytes(header)
    assert unpack_from('<III',header)==(1,1,0) and header[68:100].hex()==data['gamma']['msi']
    assert header[580:620].split(b'\0')[0].decode()==data['gamma']['guid']
    ticket=ui.memory(g,addr+slot*10208+9456,752)
    (out/(label+'-ticket.bin')).write_bytes(ticket)
    assert ticket[:256].split(b'\0')[0].decode()==A and ticket[256:512].split(b'\0')[0]==b'/Users/Owner'
    assert unpack_from('<QII',ticket,512)==(generation,1,2)
    assert ticket[632:752]==record[76:196]
with boot(work,clone,out,'cancel') as (g,p):
    assert not focus(B,'other')
    ask('cancel')
    before=files.entries(g)
    at=len(g.log())
    p.desktop(12004,True)
    p.drain()
    assert files.entries(g)==before
    assert not any(row[5]==12003 for row in files.controls(g))
    assert any(row[5]==12308 for row in files.controls(g))
    assert 'M8_CPL3_CREATED' not in g.log()[at:] and 'M8_JOB_DONE' not in g.log()[at:]
    save(out/'back.json',dict(log=g.log()[at:],actions=[row[5] for row in files.controls(g)]))
    shot(g,out,'back')
cancelled=snapshot('cancelled')
assert classified==cancelled
with boot(work,clone,out,'cold') as (g,p):
    run(B,'required.exe','peer-after-cancel','S %08x'%vals['peer'])
    assert not focus(B,'other-after-cancel')
    assert focus(A,'requested-after-cancel')
assert snapshot('cold')==classified
assert digest(disk(base))==orig['disk']
save(out/'cancelled.json',dict(disk=digest(clone),pin=PIN))
original=clone
work,clone,proof=copy_sparse(original,'qa13resolve')
assert proof['source_sha256']==proof['clone_sha256']==load(out/'cancelled.json')['disk']
save(out/'positive-source.json',proof)
(out/'positive-disk').write_text(str(clone))
with boot(work,clone,out,'positive') as (g,p):
    ask('install')
    console=task(g,p,12003,timeout=420)
    (out/'install.txt').write_text(console,encoding='utf8')
    assert C+'/product.bin' in files.entries(g)
    shot(g,out,'confirmed')
post=snapshot('added')
assert post[C+'/'+leaf]==data['gamma']['files'][leaf]
assert post[A+R]==classified[A+R]
assert post[C+'/.EngacerMSI/source.msi']==data['gamma']['msi']
with boot(work,clone,out,'resolved') as (g,p):
    run(A,'required.exe','bound','S %08x'%vals['own'])
    assert not focus(A,'cleared') and A+R not in files.entries(g)
    run(B,'required.exe','peer-final','S %08x'%vals['peer'])
    assert not focus(B,'peer-clear')
last=snapshot('resolved')
assert A+R not in last and B+R not in last
assert last=={k:v for k,v in post.items() if k!=A+R}
assert all(last[k]==v for k,v in initial.items())
assert all(k in initial or k.startswith(C+'/') for k in last)
assert digest(original)==proof['source_sha256'] and digest(disk(base))==orig['disk']
save(out/'verified.json',dict(pin=PIN,disk=digest(clone),component=C,owner=authority,generation=generation))
print('Passed',flush=True)

