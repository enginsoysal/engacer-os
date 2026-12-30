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
    self.m={0x10005b1f2:'MessageBoxW'}
    self.globals={}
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
    self.s.settimeout(360)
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
            if status.startswith('T02'):
                self.note(external_stop=status)
                return
            if not fn:raise ValueError([status,hex(pc),hex(sp),len(reg)])
            q=dict(api=fn,pc=hex(pc))
            try:
                at=lambda i:int.from_bytes(reg[8*i:8*(i+1)],'little')
                q.update(owner=hex(at(2)),style=hex(at(9)&0xffffffff),message=hex(at(3)),caption=hex(at(8)),text=self.wide(at(3)),title=self.wide(at(8)))
            except Exception as e:q.update(issue=repr(e))
            self.note(**q)
            assert self.ask(f'z1,{pc:x},1')=='OK'
            self.note(detach=self.ask('D'))
            return
    except Exception as e:
        self.note(error=repr(e))
