/* Host unit test. Substitute the NIC, clock and random input only. Double
 * the source-port draw to force a collision between the two TCP channels. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <engine/network/tcp.h>
#include <engine/network/network.h>
static const uint32_t here=0xc0000201,there=0xc0000202;
static unsigned sends;
static uint16_t ports[2];
static uint32_t ack[2];
static void check(int ok){if(!ok)abort();}
uint64_t m3_clock_ticks(void){return 1;}
void net7_schedule(void){}
net7_configuration net7_current(void){return (net7_configuration){.state=NET7_CONNECTED,.address=here};}
unsigned net7_random(void *p,unsigned n){memset(p,42,n);return 1;}
unsigned net7_send_ipv4(uint32_t addr,unsigned proto,const void *data,unsigned bytes){
 net7_ipv4 ip={here,addr,data,bytes,proto};
 net7_tcp seg;
 check(!net7_read_tcp(&ip,&seg)&&seg.destination==8181&&addr==there);
 if(seg.flags==2){
  check(sends<2);
  ports[sends]=seg.source;
  ack[sends++]=seg.sequence+1;
 }
 return 0;
}
static void reply(unsigned i,int syn,const char *text){
 uint8_t bytes[128]={0};
 unsigned n=20+(unsigned)strlen(text);
 net7_put16(bytes,8181);net7_put16(bytes+2,ports[i]);
 net7_put32(bytes+4,1001-syn);net7_put32(bytes+8,ack[i]);
 bytes[12]=80;bytes[13]=syn?18:16;
 net7_put16(bytes+14,4096);
 memcpy(bytes+20,text,n-20);
 net7_put16(bytes+16,net7_checksum(bytes,n,net7_pseudo(there,here,6,n)));
 net7_ipv4 ip={there,here,bytes,n,6};
 tcp7_receive(&ip);
}
int main(void){
 check(!tcp7_connect(there,8181)&&!tcp7_app_connect(there,8181));
 tcp7_pump();
 check(sends==2&&ports[0]!=ports[1]&&ports[1]==tcp7_app_port());
 reply(1,1,"");
 check(tcp7_app_status()==TCP7_OPEN&&tcp7_status()==TCP7_CONNECTING);
 reply(0,1,"");
 check(tcp7_status()==TCP7_OPEN);
 reply(0,0,"native");reply(1,0,"application");
 char b[16];
 check(tcp7_app_read(b,sizeof(b),1)==11&&!memcmp(b,"application",11));
 check(tcp7_app_read(b,sizeof(b),0)==11&&!memcmp(b,"application",11));
 check(!tcp7_app_read(b,sizeof(b),0));
 tcp7_app_abort();
 check(tcp7_status()==TCP7_OPEN&&tcp7_read(b,sizeof(b))==6&&!memcmp(b,"native",6));
 tcp7_abort();
 check(!tcp7_active());
 puts("Two concurrent streams to the same endpoint, colliding port draw, independent data, peek and close passed.");
}
