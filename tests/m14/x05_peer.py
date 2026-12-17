"""Isolated QEMU Ethernet peer. DHCP, ARP, DNS and a single short HTTP exchange."""
import secrets
import socket
import struct
import threading
import time

pack=struct.pack
guest=socket.inet_aton("10.0.2.15")
gateway=socket.inet_aton("10.0.2.2")
mac=bytes.fromhex("525400220002")


def checksum(b):
    if len(b)%2:b+=b"\0"
    total=sum(struct.unpack("!%dH"%(len(b)//2),b))
    while total>>16:total=(total&65535)+(total>>16)
    return 65535-total


class Peer:
    def __init__(self,name,profile):
        self.name=name
        self.profile=profile
        self.host=secrets.token_hex(10)+".test"
        self.path="/"+secrets.token_hex(10)
        self.port=20000+secrets.randbelow(30000)
        self.address=None
        self.events=[]
        self.records=[]
        self.seq=secrets.randbits(30)
        self.s=socket.socket(socket.AF_INET,socket.SOCK_DGRAM)
        self.s.bind(("127.0.0.1",0))
        self.s.settimeout(.2)
        with socket.socket(socket.AF_INET,socket.SOCK_DGRAM) as local:
            local.bind(("127.0.0.1",0))
            self.remote=local.getsockname()
        self.network=f"socket,id=client,udp=127.0.0.1:{self.s.getsockname()[1]},localaddr=127.0.0.1:{self.remote[1]}"

    def __enter__(self):
        self.done=False
        self.error=None
        self.thread=threading.Thread(target=self.loop,daemon=True)
        self.thread.start()
        return self

    def __exit__(self,*args):
        self.done=True
        self.thread.join()
        self.s.close()
        if self.error:raise self.error

    def loop(self):
        try:
            while not self.done:
                try:b,addr=self.s.recvfrom(65536)
                except socket.timeout:continue
                if addr==self.remote:self.reply(b)
        except Exception as exc:self.error=exc

    def frame(self,payload,incoming=False):
        self.events.append([time.monotonic_ns(),"guest" if incoming else "peer",payload.hex()])
        if not incoming:self.s.sendto(payload.ljust(60,b"\0"),self.remote)

    def reply(self,b):
        self.frame(b,True)
        remote=b[6:12]
        if b[12:14]==b"\x08\x06":
            if b[20:22]==b"\0\1" and b[38:42] in (gateway,self.address):
                self.frame(remote+mac+b[12:20]+b"\0\2"+mac+b[38:42]+remote+b[28:32])
            return
        if b[12:14]!=b"\x08\0":return
        proto=b[23]
        source=b[30:34]
        dest=guest
        pkt=b[34:14+int.from_bytes(b[16:18],"big")]
        sport,port=struct.unpack("!HH",pkt[:4])
        if proto==17:
            data=pkt[8:]
            if port==67:
                source=gateway
                dest=b"\xff"*4
                kind=2 if data[242]==1 else 5
                msg=(b"\x02"+data[1:16]+guest+gateway+data[24:240]+bytes([53,1,kind,54,4])+gateway+
                     bytes([1,4,255,255,255,0,3,4])+gateway+bytes([6,4])+gateway+bytes([51,4,0,0,14,16,255]))
                msg=msg.ljust(300,b"\0")
            elif port==53:
                query=b"".join(bytes([len(part)])+part.encode() for part in self.host.split("."))+b"\0\0\1\0\1"
                if data[12:]!=query:return
                if self.name=="unknown":
                    msg=data[:2]+bytes.fromhex("81830001000000000000")+query
                else:
                    if not self.address:self.address=bytes([10,0,2,30+secrets.randbelow(200)])
                    msg=data[:2]+bytes.fromhex("81800001000100000000")+query+bytes.fromhex("c00c000100010000003c0004")+self.address
            else:return
            result=pack("!HHHH",port,sport,8+len(msg),0)+msg
            off=6
        elif proto==6 and source==self.address:
            seq,ack=struct.unpack("!II",pkt[4:12])
            flags=pkt[13]
            body=pkt[(pkt[12]>>4)*4:]
            if flags&4:return
            payload=b""
            if flags&2:
                if port==self.port+1 or port==self.port+2:return
                if port!=self.port:return
                code=18 if self.name=="named" else 20
                start=self.seq if code==18 else 0
                end=seq+1
            elif body and self.name=="named":
                request=body.split(b"\r\n")[0].decode()
                if request!="GET "+self.path+" HTTP/1.1":return
                if not self.records:
                    label="metric_"+secrets.token_hex(8)
                    value=1000000+secrets.randbelow(9000000)
                    data=self.profile(label,value)
                    self.records.append(dict(request=request,label=label,value=value,body_hex=data.hex()))
                data=bytes.fromhex(self.records[0]["body_hex"])
                payload=b"HTTP/1.1 200 OK\r\nContent-Type: application/octet-stream\r\nConnection: close\r\nContent-Length: %d\r\n\r\n"%len(data)+data
                code,start,end=25,ack,seq+len(body)
            elif flags&1:
                code,start,end=16,ack,seq+1
            else:return
            result=pack("!HHIIBBHHH",port,sport,start,end&0xffffffff,80,code,16384,0,0)+payload
            off=16
        else:return
        check=checksum(source+dest+pack("!BBH",0,proto,len(result))+result)
        result=result[:off]+pack("!H",check or 65535)+result[off+2:]
        ip=pack("!BBHHHBBH",69,0,len(result)+20,1,0,64,proto,0)+source+dest
        self.frame(remote+mac+b"\x08\0"+ip[:10]+pack("!H",checksum(ip))+ip[12:]+result)
