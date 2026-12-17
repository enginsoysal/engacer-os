#include <engine/network/tcp.h>
#include <engine/network/network.h>
#include <engine/m3.h>

/* Separate bounded client streams for native TLS and the Windows scheduler. */
enum { FIN=1,SYN=2,RST=4,ACK=16,RX_CAPACITY=16384,MSS=1460 };
typedef struct {
    unsigned state,queued,sent,retries,ack_pending,closing,peer_fin,error;
    uint32_t remote,local,una,next,receive;
    uint16_t port,source,peer_window,mss;
    uint8_t outgoing[MSS],incoming[RX_CAPACITY];
    unsigned out_bytes,out_flags,head,used;
    uint64_t deadline,progress;
} tcp_channel;
static tcp_channel native;
#ifdef ENGINE_M14
static tcp_channel external;
#endif

static int before(uint32_t a,uint32_t b){return (int32_t)(a-b)<0;}
static unsigned emit(tcp_channel *ch,unsigned flags,uint32_t sequence,const void *data,unsigned bytes) {
    uint8_t packet[24+MSS]={0};unsigned header=(flags&SYN)?24:20;
    net7_put16(packet,ch->source);net7_put16(packet+2,ch->port);
    net7_put32(packet+4,sequence);net7_put32(packet+8,(flags&ACK)?ch->receive:0);
    packet[12]=(uint8_t)((header/4)<<4);packet[13]=(uint8_t)flags;
    net7_put16(packet+14,(uint16_t)(RX_CAPACITY-ch->used));
    if(flags&SYN){packet[20]=2;packet[21]=4;net7_put16(packet+22,MSS);}
    if(bytes)memcpy(packet+header,data,bytes);
    net7_put16(packet+16,net7_checksum(packet,header+bytes,net7_pseudo(ch->local,ch->remote,6,header+bytes)));
    return net7_send_ipv4(ch->remote,6,packet,header+bytes);
}
static void fail(tcp_channel *ch,unsigned error){ch->error=error;ch->state=TCP7_FAILED;ch->queued=ch->ack_pending=0;}
unsigned tcp7_status(void){return native.state;}
static unsigned active(tcp_channel *ch){return ch->state>=TCP7_CONNECTING&&ch->state<=TCP7_CLOSING;}
static void channel_abort(tcp_channel *ch){
    if(active(ch))(void)emit(ch,RST|ACK,ch->next,0,0);
    memset(ch,0,sizeof(*ch));
}
static unsigned channel_connect(tcp_channel *ch,uint32_t address,unsigned port){
    if(active(ch)||!address||!port||port>65535)return 1;
    net7_configuration config=net7_current();uint32_t random[2];
    if(config.state!=NET7_CONNECTED||!net7_random(random,sizeof(random)))return 1;
    memset(ch,0,sizeof(*ch));ch->remote=address;ch->local=config.address;
    ch->port=(uint16_t)port;ch->source=(uint16_t)(49152+(random[1]%16384));
#ifdef ENGINE_M14
    tcp_channel *other=ch==&native?&external:&native;
    if(active(other)&&ch->source==other->source)ch->source^=1;
#endif
    ch->una=random[0];ch->next=ch->una+1;ch->mss=536;
    ch->state=TCP7_CONNECTING;ch->queued=1;ch->out_flags=SYN;
    ch->progress=m3_clock_ticks();net7_schedule();return 0;
}
static unsigned channel_write(tcp_channel *ch,const void *data,unsigned bytes){
    if((ch->state!=TCP7_OPEN&&ch->state!=TCP7_PEER_CLOSED)||ch->closing||ch->queued||!data||!bytes)return 0;
    unsigned count=bytes;if(count>ch->mss)count=ch->mss;
    if(count>ch->peer_window)count=ch->peer_window;if(!count)return 0;
    memcpy(ch->outgoing,data,count);ch->out_bytes=count;ch->out_flags=ACK;
    ch->queued=1;ch->sent=ch->retries=0;ch->next=ch->una+count;
    net7_schedule();return count;
}
static unsigned channel_read(tcp_channel *ch,void *output,unsigned bytes,unsigned peek){
    if(!output)return 0;unsigned count=bytes>ch->used?ch->used:bytes;
    uint8_t *out=output;for(unsigned i=0;i<count;++i)out[i]=ch->incoming[(ch->head+i)%RX_CAPACITY];
    if(peek)return count;
    ch->head=(ch->head+count)%RX_CAPACITY;ch->used-=count;
    if(count){ch->ack_pending=1;net7_schedule();}return count;
}
static void channel_close(tcp_channel *ch){if(active(ch)){ch->closing=1;net7_schedule();}}
static unsigned peer_mss(const net7_ipv4 *ip,unsigned *result){
    unsigned header=(ip->data[12]>>4)*4;*result=536;
    for(unsigned pos=20;pos<header;){
        unsigned kind=ip->data[pos++];if(!kind)return 1;if(kind==1)continue;
        if(pos>=header)return 0;unsigned size=ip->data[pos++];
        if(size<2||size-2>header-pos)return 0;
        if(kind==2){if(size!=4)return 0;unsigned value=net7_get16(ip->data+pos);if(!value)return 0;*result=value>MSS?MSS:value;}
        pos+=size-2;
    }
    return 1;
}
static void channel_receive(tcp_channel *ch,const net7_ipv4 *ip){
    net7_tcp packet;
    if(!active(ch)||ip->source!=ch->remote||ip->destination!=ch->local||net7_read_tcp(ip,&packet)||
       packet.source!=ch->port||packet.destination!=ch->source)return;
    uint64_t now=m3_clock_ticks();
    if(ch->state==TCP7_CONNECTING){
        if((packet.flags&(RST|ACK))==(RST|ACK)&&packet.acknowledgement==ch->next){fail(ch,10061);return;}
        unsigned mss;
        if((packet.flags&(SYN|ACK|RST|FIN))!=(SYN|ACK)||packet.acknowledgement!=ch->next||packet.bytes||!peer_mss(ip,&mss))return;
        ch->receive=packet.sequence+1;ch->una=ch->next;ch->queued=ch->sent=0;
        ch->mss=(uint16_t)mss;ch->peer_window=packet.window;ch->state=TCP7_OPEN;
        ch->ack_pending=1;ch->progress=now;net7_schedule();return;
    }
    if(packet.flags&RST){if(packet.sequence==ch->receive)fail(ch,10054);else ch->ack_pending=1;net7_schedule();return;}
    if(packet.flags&SYN){ch->ack_pending=1;net7_schedule();return;}
    /* Out-of-window segments cannot change send state or the advertised window. */
    uint32_t end=packet.sequence+packet.bytes+!!(packet.flags&FIN);
    if(before(ch->receive,packet.sequence)||before(end,ch->receive)){
        ch->ack_pending=1;net7_schedule();return;
    }
    if(!(packet.flags&ACK)||before(packet.acknowledgement,ch->una)||before(ch->next,packet.acknowledgement))return;
    ch->peer_window=packet.window;
    if(ch->queued&&ch->sent&&packet.acknowledgement==ch->next){
        unsigned was_fin=ch->out_flags&FIN;
        ch->una=ch->next;ch->queued=ch->sent=ch->out_bytes=0;ch->progress=now;
        if(was_fin&&ch->peer_fin){ch->state=TCP7_CLOSED;return;}
    }
    unsigned skip=ch->receive-packet.sequence;
    if(skip>packet.bytes)skip=packet.bytes;
    unsigned count=packet.bytes-skip;
    if(ch->peer_fin&&count){ch->ack_pending=1;net7_schedule();return;}
    if(count>RX_CAPACITY-ch->used){ch->ack_pending=1;net7_schedule();return;}
    for(unsigned n=0;n<count;++n)ch->incoming[(ch->head+ch->used+n)%RX_CAPACITY]=packet.data[skip+n];
    ch->used+=count;ch->receive+=count;
    if(count){ch->progress=now;ch->ack_pending=1;}
    if((packet.flags&FIN)&&packet.sequence+packet.bytes==ch->receive){
        if(!ch->peer_fin){++ch->receive;ch->peer_fin=1;ch->progress=now;
            if(ch->state==TCP7_CLOSING&&!ch->queued){(void)emit(ch,ACK,ch->next,0,0);ch->state=TCP7_CLOSED;return;}
            if(ch->state==TCP7_OPEN)ch->state=TCP7_PEER_CLOSED;}
        ch->ack_pending=1;
    } else if(packet.flags&FIN)ch->ack_pending=1;
    if(count||ch->ack_pending||ch->closing)net7_schedule();
}
static void channel_pump(tcp_channel *ch){
    if(!active(ch))return;uint64_t now=m3_clock_ticks();
    net7_configuration config=net7_current();
    if(config.state!=NET7_CONNECTED||config.address!=ch->local){fail(ch,10051);return;}
    if(now-ch->progress>=3000){fail(ch,10060);return;}
    if(ch->ack_pending&&!emit(ch,ACK,ch->next,0,0))ch->ack_pending=0;
    if(ch->closing&&!ch->queued&&ch->state!=TCP7_CLOSING){
        ch->state=TCP7_CLOSING;ch->out_flags=FIN|ACK;ch->out_bytes=0;
        ch->next=ch->una+1;ch->queued=1;ch->sent=ch->retries=0;
    }
    if(ch->queued&&(!ch->sent||now>=ch->deadline)){
        if(ch->sent&&ch->retries>=4){fail(ch,10060);return;}
        if(!emit(ch,ch->out_flags,ch->una,ch->outgoing,ch->out_bytes)){
            if(ch->sent)++ch->retries;ch->sent=1;ch->deadline=now+(100u<<(ch->retries<3?ch->retries:3));
        }
    }
}

unsigned tcp7_connect(uint32_t ip,unsigned port){return channel_connect(&native,ip,port);}
unsigned tcp7_write(const void *p,unsigned n){return channel_write(&native,p,n);}
unsigned tcp7_read(void *p,unsigned n){return channel_read(&native,p,n,0);}
void tcp7_close(void){channel_close(&native);}
void tcp7_abort(void){channel_abort(&native);}
void tcp7_receive(const net7_ipv4 *ip){
    channel_receive(&native,ip);
#ifdef ENGINE_M14
    channel_receive(&external,ip);
#endif
}
void tcp7_pump(void){
    channel_pump(&native);
#ifdef ENGINE_M14
    channel_pump(&external);
#endif
}
unsigned tcp7_active(void){
#ifdef ENGINE_M14
    if(active(&external))return 1;
#endif
    return active(&native);
}
#ifdef ENGINE_M14
unsigned tcp7_app_connect(uint32_t ip,unsigned port){return channel_connect(&external,ip,port);}
unsigned tcp7_app_error(void){return external.error;}
unsigned tcp7_app_status(void){return external.state;}
unsigned tcp7_app_write(const void *p,unsigned n){return channel_write(&external,p,n);}
unsigned tcp7_app_read(void *p,unsigned n,unsigned peek){return channel_read(&external,p,n,peek);}
void tcp7_app_close(void){channel_close(&external);}
void tcp7_app_abort(void){channel_abort(&external);}
unsigned tcp7_app_port(void){return external.source;}
uint32_t tcp7_app_address(void){return external.local;}
#endif
