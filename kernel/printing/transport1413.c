#include <engine/printing/transport1413.h>
#include <engine/network/network.h>
#include <engine/network/http.h>
#include <engine/network/clock.h>
#include <engine/network/tls.h>
#include <engine/m3.h>
#include <engine/process.h>

struct transfer1413 {
    uint64_t owner,started,document_bytes,document_sent;
    uint32_t request_id,address;
    unsigned state,header_bytes,header_sent,prefix_bytes,prefix_sent,reply_bytes;
    unsigned chunk_bytes,chunk_sent;
    net7_url url;
    http7_response http;
    ipp1413_reply reply;
    ipp1413_read_document read;
    void *context;
    char header[1536];
    uint8_t prefix[1536],response[8192],chunk[4096];
};
#define TRANSFER1413_PAGES ((sizeof(struct transfer1413)+4095)/4096)
static struct transfer1413 *current_transfer;
#define transfer (*current_transfer)

static unsigned active(void){
    return current_transfer&&transfer.state>=IPP1413_RESOLVING&&transfer.state<=IPP1413_RECEIVING;
}
static void finish(unsigned state){
    tls7_abort();
    net7_transfer_release(NET7_TRANSFER_PRINT);
    transfer.read=0;
    transfer.context=0;
    memset(transfer.chunk,0,sizeof(transfer.chunk));
    transfer.state=state;
}

static void header_text(const char *text){
    while(*text)transfer.header[transfer.header_bytes++]=*text++;
}
static void header_number(uint64_t number){
    char digits[21];
    unsigned count=0;
    do{
        digits[count++]=(char)('0'+number%10);
        number/=10;
    }while(number);
    while(count)transfer.header[transfer.header_bytes++]=digits[--count];
}

static unsigned prepare(const char *printer,unsigned operation,uint32_t request_id,
                        uint32_t job_id,const char *format,const char *job_name,uint64_t document_bytes){
    static const char scheme[]="ipps://";
    char url[1026]="https://";
    unsigned size=0;
    while(size<1024&&printer[size])++size;
    if(size<8||size==1024||memcmp(printer,scheme,sizeof(scheme)-1))return 1;
    memcpy(url+8,printer+7,size-7);
    url[size+1]=0;
    if(net7_parse_url(url,&transfer.url))return 1;
    unsigned port_explicit=0;
    for(unsigned n=7;n<size&&printer[n]!='/'&&printer[n]!='?';++n)port_explicit|=printer[n]==':';
    if(!port_explicit)transfer.url.port=631;
    transfer.prefix_bytes=ipp1413_request(transfer.prefix,sizeof(transfer.prefix),
                                          operation,request_id,printer,job_id,format,job_name);
    if(!transfer.prefix_bytes)return 1;
    /* The bounded original URI limits the combined host, path and headers. */
    header_text("POST ");
    header_text(transfer.url.path);
    header_text(" HTTP/1.1\r\nHost: ");
    header_text(transfer.url.host);
    header_text(":");
    header_number(transfer.url.port);
    header_text("\r\nContent-Type: application/ipp\r\nAccept: application/ipp\r\nContent-Length: ");
    header_number(transfer.prefix_bytes+document_bytes);
    header_text("\r\nConnection: close\r\n\r\n");
    return 0;
}

unsigned ipp1413_start(uint64_t owner,const char *printer,unsigned operation,uint32_t request_id,
                       uint32_t job_id,const char *format,const char *job_name,uint64_t document_bytes,
                       ipp1413_read_document read_document,void *context){
    if(!owner||!printer||active()||(current_transfer&&transfer.owner!=owner))return 1;
    if(operation==IPP1413_PRINT_JOB?(!read_document||!document_bytes||document_bytes>64u*1024*1024)
                                  :(read_document||document_bytes))return 1;
    if(net7_transfer_acquire(NET7_TRANSFER_PRINT))return 1;
    if(!current_transfer){
        current_transfer=(struct transfer1413 *)(uintptr_t)pages_alloc_run(TRANSFER1413_PAGES);
        if(!current_transfer){
            net7_transfer_release(NET7_TRANSFER_PRINT);
            return 1;
        }
    }
    memset(&transfer,0,sizeof(transfer));
    transfer.owner=owner;
    unsigned invalid=prepare(printer,operation,request_id,job_id,format,job_name,document_bytes);
    if(!invalid)transfer.address=tls1413_print_address(transfer.url.host);
    if(invalid||(!transfer.address&&net7_resolve(transfer.url.host))){
        finish(IPP1413_FAILED);
        ipp1413_release(owner);
        return 1;
    }
    transfer.document_bytes=document_bytes;
    transfer.request_id=request_id;
    transfer.read=read_document;
    transfer.context=context;
    transfer.started=m3_clock_ticks();
    transfer.state=IPP1413_RESOLVING;
    net7_schedule();
    return 0;
}

unsigned ipp1413_status(uint64_t owner,ipp1413_reply *reply){
    if(!owner||!current_transfer||transfer.owner!=owner)return IPP1413_IDLE;
    if(reply&&transfer.state==IPP1413_COMPLETE)*reply=transfer.reply;
    return transfer.state;
}
void ipp1413_cancel(uint64_t owner){
    if(owner&&active()&&transfer.owner==owner)finish(IPP1413_CANCELLED);
}
void ipp1413_release(uint64_t owner){
    if(!owner||!current_transfer||transfer.owner!=owner)return;
    ipp1413_cancel(owner);
    uint64_t base=(uint64_t)(uintptr_t)current_transfer;
    current_transfer=0;
    for(unsigned i=0;i<TRANSFER1413_PAGES;++i)page_free(base+(uint64_t)i*4096);
}

static unsigned receive_body(void *context,const void *bytes,unsigned size){
    (void)context;
    if(size>sizeof(transfer.response)-transfer.reply_bytes)return 1;
    memcpy(transfer.response+transfer.reply_bytes,bytes,size);
    transfer.reply_bytes+=size;
    return 0;
}
static unsigned send_part(const void *data,unsigned length,unsigned *offset){
    if(*offset<length)*offset+=tls7_write((const uint8_t *)data+*offset,length-*offset);
    return *offset==length;
}

void ipp1413_pump(void){
    if(!active())return;
    if(net7_current().state!=NET7_CONNECTED||m3_clock_ticks()-transfer.started>30000){
        finish(IPP1413_FAILED);
        return;
    }
    if(transfer.state==IPP1413_RESOLVING){
        uint32_t address=transfer.address;
        unsigned dns=address?NET7_DNS_READY:net7_dns_status(&address);
        if(dns==NET7_DNS_PENDING)return;
        clock7_time now;
        if(dns!=NET7_DNS_READY||clock7_read(&now)||
           tls1413_start_print(transfer.url.host,address,transfer.url.port,now.days,now.seconds)){
            finish(IPP1413_FAILED);
            return;
        }
        http7_init(&transfer.http);
        transfer.state=IPP1413_CONNECTING;
    }
    unsigned status=tls7_status();
    if(status==TLS7_FAILED||status==TLS7_CLOSED){
        finish(IPP1413_FAILED);
        return;
    }
    if(status==TLS7_CONNECTING)return;
    uint8_t buffer[2048];
    unsigned received=tls7_read(buffer,sizeof(buffer));
    if(received&&http7_feed(&transfer.http,buffer,received,receive_body,0)){
        finish(IPP1413_FAILED);
        return;
    }
    if(transfer.http.state==HTTP7_REDIRECT||
       (status==TLS7_PEER_CLOSED&&!received&&http7_finish(&transfer.http))){
        finish(IPP1413_FAILED);
        return;
    }
    if(transfer.http.state==HTTP7_DONE){
        unsigned ok=!memcmp(transfer.http.content_type,"application/ipp",16)&&
            ipp1413_response(transfer.response,transfer.reply_bytes,transfer.request_id,&transfer.reply)&&
            (transfer.state==IPP1413_RECEIVING||transfer.reply.status_code>=0x0400);
        finish(ok?IPP1413_COMPLETE:IPP1413_FAILED);
        return;
    }
    if(status==TLS7_PEER_CLOSED)return;
    if(transfer.state==IPP1413_RECEIVING)return;
    transfer.state=IPP1413_SENDING;
    if(!send_part(transfer.header,transfer.header_bytes,&transfer.header_sent)||
       !send_part(transfer.prefix,transfer.prefix_bytes,&transfer.prefix_sent))return;
    if(transfer.document_sent<transfer.document_bytes){
        if(transfer.chunk_sent==transfer.chunk_bytes){
            uint64_t remaining=transfer.document_bytes-transfer.document_sent;
            transfer.chunk_bytes=remaining>sizeof(transfer.chunk)?sizeof(transfer.chunk):(unsigned)remaining;
            transfer.chunk_sent=0;
            if(transfer.read(transfer.context,transfer.document_sent,transfer.chunk,transfer.chunk_bytes)){
                finish(IPP1413_FAILED);
                return;
            }
        }
        unsigned previous=transfer.chunk_sent;
        (void)send_part(transfer.chunk,transfer.chunk_bytes,&transfer.chunk_sent);
        transfer.document_sent+=transfer.chunk_sent-previous;
    }
    if(transfer.document_sent==transfer.document_bytes)transfer.state=IPP1413_RECEIVING;
}
