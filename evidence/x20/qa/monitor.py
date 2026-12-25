"""Read-only QEMU memory observation with one temporary hardware breakpoint."""
import socket,struct,re
class Stop:
    def __init__(self,vm,port,at):
        vm.qmp('stop')
        self.socket=socket.create_connection(('127.0.0.1',port),timeout=30)
        self.stream=self.socket.makefile('rb')
        self.spec='1,'+format(at,'x')+',1'

        self.send('?')
        assert self.response()[0] in 'TS'
        self.send('Z'+self.spec)
        assert self.response()=='OK'
        self.send('c')
    def send(self,s):
        b=s.encode()
        self.socket.sendall(b'$'+b+b'#'+('%02x'%(sum(b)%256)).encode())
        assert self.stream.read(1)==b'+'
    def response(self):
        assert self.stream.read(1)==b'$'
        b=b''
        while True:
            c=self.stream.read(1)
            assert c
            if c==b'#':break
            b+=c
        assert int(self.stream.read(2),16)==sum(b)%256
        self.socket.sendall(b'+')
        return b.decode()
    def stopped(self):
        result=self.response()
        assert result[:3] in ('T05','S05'),result
        return result
    def release(self):
        self.send('z'+self.spec)
        assert self.response()=='OK'
        self.send('D')
        assert self.response()=='OK'
        self.stream.close()
        self.socket.close()
