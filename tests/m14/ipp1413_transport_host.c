/* Exercise the real print transport with a short-write, fragmented TLS peer. */
#include <engine/printing/transport1413.h>
#include <engine/network/network.h>
#include <engine/network/tls.h>
#include <engine/network/clock.h>
#include <engine/m3.h>

static unsigned lease,connected,sent,read_at,transfer_pages;
static _Alignas(4096) unsigned char page_buffer[8*4096];
uint64_t pages_alloc_run(unsigned count){
 if(transfer_pages||count>sizeof(page_buffer)/4096)return 0;
 transfer_pages=count;
 return (uint64_t)(uintptr_t)page_buffer;
}
void page_free(uint64_t address){
 if(address>=(uint64_t)(uintptr_t)page_buffer&&address<(uint64_t)(uintptr_t)(page_buffer+sizeof(page_buffer)))
  --transfer_pages;
}
static unsigned char request[2048];
static const char pdf[]="%PDF-1.4\nPrint test\n";
/* HTTP 200, IPP successful-ok, printer job ID 9. */
static const char response[]=
 "HTTP/1.1 200 OK\r\nContent-Type: application/ipp\r\nContent-Length: 149\r\n\r\n"
 "\x01\x01\x00\x00\x00\x00\x00\x07\x01"
 "\x47\x00\x12\x61\x74\x74\x72\x69\x62\x75\x74\x65\x73\x2d\x63\x68\x61\x72\x73\x65\x74\x00\x05\x75\x74\x66\x2d\x38"
 "\x48\x00\x1b\x61\x74\x74\x72\x69\x62\x75\x74\x65\x73\x2d\x6e\x61\x74\x75\x72\x61\x6c\x2d\x6c\x61\x6e\x67\x75\x61\x67\x65\x00\x02\x65\x6e"
 "\x02"
 "\x45\x00\x07\x6a\x6f\x62\x2d\x75\x72\x69\x00\x1f\x69\x70\x70\x73\x3a\x2f\x2f\x70\x72\x69\x6e\x74\x65\x72\x2e\x74\x65\x73\x74\x2f\x69\x70\x70\x2f\x70\x72\x69\x6e\x74\x2f\x39"
 "\x21\x00\x06\x6a\x6f\x62\x2d\x69\x64\x00\x04\x00\x00\x00\x09"
 "\x23\x00\x09\x6a\x6f\x62\x2d\x73\x74\x61\x74\x65\x00\x04\x00\x00\x00\x03"
 "\x03";

unsigned net7_transfer_acquire(unsigned owner){
 if(lease)return 1;
 lease=owner;
 return 0;
}
void net7_transfer_release(unsigned owner){if(lease==owner)lease=0;}
uint32_t tls1413_print_address(const char *host){return !memcmp(host,"printer.test",13)?0x0a000202:0;}
unsigned net7_resolve(const char *host){(void)host;return 1;}
unsigned net7_dns_status(uint32_t *address){*address=1;return NET7_DNS_READY;}
net7_configuration net7_current(void){return (net7_configuration){.state=NET7_CONNECTED};}
void net7_schedule(void){}
uint64_t m3_clock_ticks(void){return 1;}
unsigned clock7_read(clock7_time *time){time->days=1;time->seconds=0;return 0;}
unsigned tls1413_start_print(const char *host,uint32_t address,unsigned port,uint32_t days,uint32_t seconds){
 if(memcmp(host,"printer.test",13)||address!=0x0a000202||port!=631||days!=1||seconds)return 1;
 connected=1;
 return 0;
}
unsigned tls7_status(void){return connected?TLS7_READY:TLS7_CLOSED;}
void tls7_abort(void){connected=0;}
unsigned tls7_write(const void *data,unsigned bytes){
 if(!connected||sent>=sizeof(request)||!bytes)return 0;
 if(bytes>13)bytes=13;
 if(bytes>sizeof(request)-sent)bytes=sizeof(request)-sent;
 memcpy(request+sent,data,bytes);
 sent+=bytes;
 return bytes;
}
unsigned tls7_read(void *data,unsigned bytes){
 if(sent<sizeof(pdf)-1||memcmp(request+sent-(sizeof(pdf)-1),pdf,sizeof(pdf)-1))return 0;
 if(bytes>7)bytes=7;
 unsigned remaining=(unsigned)sizeof(response)-1-read_at;
 if(bytes>remaining)bytes=remaining;
 memcpy(data,response+read_at,bytes);
 read_at+=bytes;
 return bytes;
}
static unsigned document(void *context,uint64_t offset,void *out,unsigned bytes){
 if(context||offset>sizeof(pdf)-1||bytes>sizeof(pdf)-1-offset)return 1;
 memcpy(out,pdf+offset,bytes);
 return 0;
}
__declspec(dllexport) unsigned run_print1413(void){
 if(ipp1413_start(17,"ipps://printer.test/ipp/print",IPP1413_PRINT_JOB,7,0,
                  "application/pdf","Wire title",sizeof(pdf)-1,document,0))return 1;
 if(!ipp1413_start(18,"ipps://printer.test/ipp/print",IPP1413_PRINT_JOB,8,0,
                   "application/pdf","Wire title",sizeof(pdf)-1,document,0))return 2;
 ipp1413_cancel(18);
 if(ipp1413_status(17,0)!=IPP1413_RESOLVING||lease!=NET7_TRANSFER_PRINT)return 3;
 for(unsigned step=0;step<128&&ipp1413_status(17,0)<IPP1413_COMPLETE;++step)ipp1413_pump();
 ipp1413_reply reply;
 if(ipp1413_status(17,&reply)!=IPP1413_COMPLETE||reply.job_id!=9||reply.job_state!=3||reply.status_code)return 4;
 if(lease||connected||ipp1413_status(18,0)!=IPP1413_IDLE)return 5;
 ipp1413_release(17);
 if(!ipp1413_start(18,"ipp://printer.test/ipp/print",IPP1413_PRINT_JOB,8,0,
                   "application/pdf","Wire title",sizeof(pdf)-1,document,0)||lease)return 6;
 return ipp1413_status(17,0)!=IPP1413_IDLE||transfer_pages?7:0;
}
__declspec(dllexport) unsigned request_bytes1413(void){return sent;}
__declspec(dllexport) const void *request_data1413(void){return request;}
