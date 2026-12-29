c=desktop.c
def capture(tag):
 p.drain()
 time.sleep(.65)
 deadline=time.monotonic()+70
 retries=0
 while True:
  g.qmp('stop')
  try:
   sample=raw(tag)
   shot(g,out,tag)
   break
  except AssertionError:
   retries+=1
   if time.monotonic()>deadline:raise
  finally:g.qmp('cont')
  time.sleep(.5)
 v=desktop.app_view(g)
 state=dict(retries=retries,text=bytes(v.text).hex(),length=v.length,dirty=v.dirty,cursor=v.cursor,png=h.sha((out/(tag+'.png')).read_bytes()))
 print(tag,state,flush=True)
 if tag.endswith('-save'):
  address,n=ui.symbol('apps',installed=True)
  slot=files.model(g)[0]
  buf=ui.memory(g,address+slot*(n//8),n//8)
  state['write_denial']=b'Write access denied.' in buf
  state['write_allowed']=b'Saved to the displayed file path.' in buf
 report['actions'][tag]=state
 save()
 return bytes(v.text),sample
def open_doc(name,blocked=False):
 desktop.close_all(g,p)
 desktop.launch(g,p,'text editor',2)
 p.desktop(54000,True);p.desktop(54016,True)
 row=files.entries(g)[docs+name]['index']
 for _ in range(128):
  if any(control[5]==55000+row for control in files.controls(g)):
   p.desktop(55000+row,True)
   pos=len(g.log())
   c.key(g,'ret')
   if blocked:
    addr,n=ui.symbol('picker12',installed=True)
    deadline=time.monotonic()+60
    while b'Read access denied.' not in ui.memory(g,addr,min(n,3072)):
     if time.monotonic()>deadline:raise ValueError('No refusal from Text Editor')
     time.sleep(.35)
    observed=ui.memory(g,addr,min(n,3072))
    loc=observed.index(b'Read access denied.')
    report.setdefault('refusals',[]).append(observed[loc:].split(b'\0')[0].decode())
    assert 'M128_TEXT_OPENED' not in g.log()[pos:]
   else:g.wait('M128_TEXT_OPENED',pos,70)
   p.drain();return
  p.desktop(54023,True)
 raise ValueError(name)
def attempt(name,tag,tail,denied):
 open_doc(name)
 ed,fileset=capture(tag+'-open')
 assert ed==value
 c.key(g,'ctrl','end')
 c.type_text(g,tail)
 p.drain()
 assert bytes(desktop.app_view(g).text)==value+tail.encode()
 start=len(g.log())
 c.key(g,'ctrl','s')
 deadline=time.monotonic()+80
 while not re.search('M7_DOCUMENT_SAVE_FAILED|M7_DOCUMENT_SAVED',g.log()[start:]):
  if time.monotonic()>deadline:raise TimeoutError(g.log()[-500:])
  time.sleep(.1)
 p.drain()
 text,fileset=capture(tag+'-save')
 assert text==value+tail.encode()
 assert bytes.fromhex(fileset[name]['raw'])==(value if denied else text)
 report['actions'][tag+'-save']['log']=g.log()[start:]
 save()
def run(boot):
 global g,p
 tag='boot'+str(boot)
 vm=ui.guest(work/tag,disk,media='installed',ready='M7_DESKTOP_READY',ram=512,extra=['-cpu','max,x2apic=off,rdrand=on'])
 ui.s.normal_boot(vm)
 default=vm.wait
 vm.wait=lambda tag,*rest,**kw: default(tag,*rest,**kw) if rest or kw else default(tag,0,600)
 assert not any('.iso' in s.lower() or 'blkdebug' in s for s in vm.args)
 print(tag,flush=True)
 try:
  with vm as g:
   g.sock.settimeout(120)
   assert 'M7_DESKTOP_READY build='+build in g.log()
   report['boots'][tag]=[x['cpu-index'] for x in g.qmp('query-cpus-fast')]
   p=ui.Pointer(g);p.drain();c.key(g,'esc')
   try:
    if boot==1:attempt(names[0],'control',' alpha',False)
    open_doc(names[2],boot<3)
    ed,fileset=capture(tag+'-read')
    if boot<3:
     assert ed==b'' and bytes.fromhex(fileset[names[2]]['raw'])==value
     c.key(g,'esc')
    else:assert ed==value
    attempt(names[1],tag+'-write',' omega',boot<3)
   except BaseException:
    shot(g,out,'failure'+tag)
    raise
 finally:
  if vm.serial.exists():(out/(tag+'.log')).write_bytes(vm.log().encode())
  raw(tag+'-end')
for boot in (1,2):run(boot)
set_rights(False)
raw('restored')
run(3)
assert h.digest(h.disk(src))==orig['disk']
print('completed',flush=True)
