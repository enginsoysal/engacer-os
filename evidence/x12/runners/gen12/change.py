def current(g,window):
 start,length=ui.symbol('apps',installed=True)
 assert length==8*10208 and desktop.f.model(g)[0]==window['slot']
 assert window in desktop.records(g)
 return ui.memory(g,start+window['slot']*10208,10208)
def target(g,window,phase):
 raw=current(g,window)[9456:]
 path=raw[:256].split(b'\0')[0].decode()
 user=raw[256:512].split(b'\0')[0].decode()
 generation,present,command=struct.unpack_from('<QII',raw,512)
 assert path==A and user=='/Users/Owner' and generation>0 and present and command==2,(path,user,generation,present,command)
 record=dict(window=window,root=path,user=user,generation=generation,command=command,sha256=sha(raw))
 print(phase,record,flush=True)
 save(out/(phase+'.json'),record)
 (out/(phase+'.bin')).write_bytes(raw)
 return record
def product(g,p,root):
 window=desktop.launch(g,p,'windows apps',19)
 p.desktop(12208,True)
 entries=files.entries(g)
 pair=sorted([A,B],key=lambda path:entries[path]['index'])
 p.desktop(12200+pair.index(root),True)
 return window
def selection(g,p,phase):
 print(phase,'choose',flush=True)
 window=product(g,p,A)
 p.desktop(12304,True)
 assert desktop.c.flag(g,'picker12')==9
 p.desktop(54019,True)
 desktop.c.key(g,'ctrl','a')
 desktop.c.type_text(g,D[:-1])
 desktop.c.key(g,'ret')
 p.drain()
 choose_file(g,p,D+'gamma.msi')
 p.desktop(54011,True)
 baseline=files.entries(g)
 print(task(g,p,12000)[-150:],flush=True)
 assert files.entries(g)==baseline
 p.desktop(12001,True)
 shot(g,out,phase)
 return window,target(g,window,phase)
def probe(g,p,root,expectedT,expectedC,label):
 desktop.close_all(g,p)
 product(g,p,root)
 p.desktop(12301,True)
 choose_file(g,p,root+'/probe.exe')
 output=task(g,p,54011)
 (out/(label+'.txt')).write_text(output)
 got=re.findall(r'READ ([TC]) ([EV]) ([0-9a-f]{8})',output)
 wanted=[('T','V',f'{expectedT:08x}'),('C','E','0000007e') if expectedC is None else ('C','V',f'{expectedC:08x}')]
 print(label,got,flush=True)
 assert got==wanted,(got,wanted,output)
def peer(s):
 return {k:v for k,v in s.items() if k.startswith(B+'/') or k==gen+data['beta']['guid']}
def generation(s):
 with clone.open('rb') as f:
  k=gen+data['alpha']['guid']
  content=read(f,catalog(f)[1][k])
  assert sha(content)==s[k]
  return struct.unpack('<Q',content)[0]
assert peer(before) and B+'/product.bin' in before and A+'/product.bin' in before
assert all(before[root+'/'+file]==digest for root,n in [(A,'alpha'),(B,'beta')] for file,digest in data[n]['files'].items())
assert not any(k.startswith((G+'/',C+'/')) for k in before)
initial=generation(before)
values=data['values']
with boot('change') as (g,p):
 old_window,old=selection(g,p,'old')
 assert old['generation']==initial
 print('remove alpha in second window',flush=True)
 second=product(g,p,A)
 assert second['token']!=old_window['token']
 p.desktop(12002,True)
 print(task(g,p,12003,timeout=420)[-240:],flush=True)
 assert A+'/product.bin' not in files.entries(g) and B+'/product.bin' in files.entries(g)
 shot(g,out,'removed')
 install(g,p,'alpha')
 shot(g,out,'reinstalled')
 desktop.focus(g,p,old_window)
 assert target(g,old_window,'still-selected')==old
 unchanged=files.entries(g)
 at=len(g.log())
 p.desktop(12003,True);p.drain()
 raw=current(g,old_window)
 notice=raw[8488:8584].split(b'\0')[0].decode()
 print('stale result',notice,flush=True)
 shot(g,out,'refusal')
 assert 'The installation changed.' in notice
 if release:
  assert notice=='The installation changed. Select the app and its dependency again.'
  assert raw[4:12]==bytes(8) and not any(raw[9456:]),'stale ticket or review still usable'
  assert not any(row[4]==old_window['token'] and row[5] in (12003,12001) for row in files.controls(g))
 assert 'M8_CPL3_CREATED' not in g.log()[at:] and 'M8_JOB_DONE' not in g.log()[at:]
 assert files.entries(g)==unchanged
 save(out/'refusal.json',dict(notice=notice,log=g.log()[at:],ticket_cleared=not any(raw[9456:]),ready=int.from_bytes(raw[4:8],'little'),waiting=int.from_bytes(raw[8:12],'little')))
stale=state('after-refusal')
new=generation(stale)
assert new>initial and peer(before)==peer(stale)
assert not any(k.startswith((G+'/',C+'/')) for k in stale)
assert all(stale[A+'/'+file]==digest for file,digest in data['alpha']['files'].items())
with boot('renew') as (g,p):
 probe(g,p,A,values['at'],None,'missing')
 desktop.close_all(g,p)
 new_window,renewed=selection(g,p,'renewed')
 assert renewed['generation']==new
 print(task(g,p,12003,timeout=420)[-240:],flush=True)
 assert C+'/product.bin' in files.entries(g)
 shot(g,out,'succeeded')
post=state('after-renewal')
assert peer(before)==peer(post) and post[C+'/choice.dll']==data['gamma']['files']['choice.dll']
assert not any(k.startswith(G+'/') for k in post)
with boot('validate') as (g,p):
 probe(g,p,A,values['at'],values['gc'],'alpha')
 probe(g,p,B,values['bt'],values['bc'],'beta')
last=state('validated')
assert peer(before)==peer(last) and new==generation(last)
save(out/'result.json',dict(pin=pin,old=initial,new=new,peer=peer(last),notice=notice,disk=digest(clone)))
print('DONE',flush=True)
