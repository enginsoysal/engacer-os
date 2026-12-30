from pathlib import Path
import struct,socket,threading,json,re,time
class Observe:
 def __init__(self,mapping,out):
    self.out=out
    self.port_socket=socket.socket()
    self.port_socket.bind(('127.0.0.1',0))
    self.port=self.port_socket.getsockname()[1]
    self.port_socket.close()
    self.args=['-gdb','tcp:127.0.0.1:'+str(self.port)]
    self.m={0x40000000+16*i+7:name for i,(name,argc,lib) in enumerate(mapping['kernel_slots']) if name in ['IsWow64Process','IsWow64Process2','LoadLibraryW','LoadLibraryA','LoadLibraryExW','GetProcAddress','GetModuleHandleA','GetModuleHandleW','GetVersion','GetVersionExA','GetVersionExW','GetSystemInfo','GetNativeSystemInfo']}
    self.m[mapping['exports'][mapping['names'].index('MessageBoxIndirectW')]]='MessageBoxIndirectW'
    self.m[mapping['exports'][mapping['names'].index('IsProcessorFeaturePresent')]]='IsProcessorFeaturePresent'
    assert len(self.m)==15
    k=Path('build/m14-native/kernel.map').read_text()
    self.globals={name:int(re.search(r'(?m)^ *([0-9a-f]+) +.*\b'+name+r' *$',k)[1],16) for name in ['spaces142','active_space142']}
    self.events=[]
 def note(self,**kw):
    self.events.append(kw)
    (self.out/'observed.json').write_text(json.dumps(self.events,indent=2))
 def get(self):
    data=self.fd.read(1)
    if not data:raise EOFError()
    return data
 def response(self):
    while self.get()!=b'$':pass
    data=b''
    while (c:=self.get())!=b'#':data+=c
    assert int(self.fd.read(2),16)==sum(data)%256
    self.s.sendall(b'+')
    return data.decode()
 def send(self,q):
    b=q.encode()
    self.s.sendall(b'$'+b+b'#'+('%02x'%(sum(b)%256)).encode())
    assert self.get()==b'+'
 def ask(self,q):
    self.send(q)
    return self.response()
 def mem(self,a,n):
    r=self.ask(f'm{a:x},{n:x}')
    if r.startswith('E') and len(r)==3:raise ValueError(r)
    return bytes.fromhex(r)
 def num(self,a,n=4):
    return int.from_bytes(self.mem(a,n),'little')
 def narrow(self,a):
    if a<=65535:return str(a)
    out=b''
    for i in range(0,512,32):
        block=self.mem(a+i,32)
        out+=block
        if 0 in block:break
    return out.split(bytes([0]))[0].decode('cp1252',errors='replace')
 def wide(self,a):
    if a<=65535:return str(a)
    out=b''
    for i in range(0,1024,64):
        for j in struct.iter_unpack('<H',self.mem(a+i,64)):
            if not j[0]:return out.decode('utf-16le',errors='replace')
            out+=struct.pack('<H',j[0])
    return out.decode('utf-16le',errors='replace')
 def connect(self):
    self.s=socket.create_connection(('127.0.0.1',self.port),10)
    self.s.setsockopt(socket.IPPROTO_TCP,socket.TCP_NODELAY,1)
    self.s.settimeout(1300)
    self.fd=self.s.makefile('rb')
    self.ask('qSupported:qXfer:features:read+')
    self.ask('?')
    for addr in self.m:assert self.ask(f'Z1,{addr:x},1')=='OK'
    self.note(connected=True,targets=self.m,globals=self.globals)
    self.send('c')
    threading.Thread(target=self.worker,daemon=True).start()
 def worker(self):
    try:
        while True:
            status=self.response()
            thread=re.search(r'thread:([a-f0-9]+)',status)
            if thread:self.ask('Hg'+thread[1]);self.ask('Hc'+thread[1])
            reg=bytes.fromhex(self.ask('g'))
            pc=int.from_bytes(reg[128:136],'little')
            sp=int.from_bytes(reg[56:64],'little')
            eax=int.from_bytes(reg[:4],'little')
            fn=self.m.get(pc)
            if not fn:raise ValueError([status,hex(pc),hex(sp),len(reg)])
            q=dict(api=fn,pc=hex(pc),return_to=hex(self.num(sp)))
            try:
                arg=self.num(sp+4)
                if fn=='IsProcessorFeaturePresent':
                    ret=self.num(sp)
                    assert ret not in self.m
                    q.update(feature=arg,sp=hex(sp))
                    self.m[ret]='FeatureReturn'
                    assert self.ask(f'Z1,{ret:x},1')=='OK'
                elif fn=='FeatureReturn':
                    q=dict(api=fn,pc=hex(pc),sp=hex(sp),result=eax)
                elif fn=='MessageBoxIndirectW':
                    q.update(size=self.num(arg),text=self.wide(self.num(arg+12)),title=self.wide(self.num(arg+16)),style=hex(self.num(arg+20)))
                else:
                    q.update(result=eax)
                    if fn.startswith(('LoadLibrary','GetModuleHandle')):
                        q.update(path=self.wide(arg) if fn.endswith('W') else self.narrow(arg))
                        if fn=='LoadLibraryExW':q.update(flags=hex(self.num(sp+12)))
                    elif fn=='GetProcAddress':
                        q.update(module=hex(arg),name=self.narrow(self.num(sp+8)))
                    elif fn in ('IsWow64Process','IsWow64Process2'):
                        q.update(handle=hex(arg))
                        first=self.num(sp+8)
                        if eax:q.update(machine=self.num(first,2 if fn.endswith('2') else 4))
                        if eax and fn.endswith('2') and self.num(sp+12):q.update(native=self.num(self.num(sp+12),2))
                    elif fn.startswith('GetVersionEx') and eax:
                        q.update(size=self.num(arg),major=self.num(arg+4),minor=self.num(arg+8),build=self.num(arg+12),platform=self.num(arg+16))
                    elif fn in ['GetSystemInfo','GetNativeSystemInfo']:
                        q.update(arch=self.num(arg,2),page=self.num(arg+4))
                    active=self.num(self.globals['active_space142'])
                    if active>=7:raise ValueError('active')
                    space=self.num(self.globals['spaces142']+8*active,8)
                    current=self.num(space+32844)
                    if current>=16:raise ValueError('slot')
                    q.update(space=active,slot=current,last=self.num(space+33588+4*current))
            except Exception as e:q.update(issue=repr(e))
            self.note(**q)
            if fn=='LoadLibraryExW' and q.get('path','').endswith('\\UAC.dll') and (q.get('result',0)!=0 or sum(r.get('api')==fn and r.get('path','').endswith('\\UAC.dll') for r in self.events)==2):
                for gate in list(self.m):
                    assert self.ask(f'z1,{gate:x},1')=='OK'
                answer=self.ask('D')
                self.note(detach=answer,cleared=len(self.m))
                self.fd.close()
                self.s.close()
                return
            assert self.ask(f'z1,{pc:x},1')=='OK'
            step=self.ask('s')
            if not step.startswith(('T05','S05')):raise ValueError(step)
            if fn=='FeatureReturn':self.m.pop(pc)
            else:assert self.ask(f'Z1,{pc:x},1')=='OK'
            self.send('c')
    except EOFError:return
    except Exception as e:
        self.note(debug_error=repr(e))
        try:self.ask('D')
        except Exception:pass

