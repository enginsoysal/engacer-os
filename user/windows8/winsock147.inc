/* Network order is big-endian. The Win64 target is little-endian. */
static uint16_t MS f_htons(uint16_t value){return __builtin_bswap16(value);}
static uint32_t MS f_htonl(uint32_t value){return __builtin_bswap32(value);}
static uint16_t MS f_ntohs(uint16_t value){return __builtin_bswap16(value);}
static uint32_t MS f_ntohl(uint32_t value){return __builtin_bswap32(value);}

/* Winsock subset with local UDP, local streams and outbound IPv4 TCP. */
typedef struct {
 uint16_t version,high,max_sockets,max_datagram;
 uint64_t vendor;
 char description[257],status[129];
} wsa_info147;
_Static_assert(sizeof(wsa_info147)==408,"Win64 WSADATA layout");
typedef struct {uint16_t family,port;uint32_t address;uint8_t pad[8];} endpoint147;
typedef struct datagram147 {
 struct datagram147 *next;
 endpoint147 origin;
 unsigned size;
 unsigned char data[];
} datagram147;
typedef struct {
 HANDLE handle;
 uint16_t port;
 unsigned nonblocking,queued,stream,overlapped,completion_modes;
 HANDLE completion,key;
 datagram147 *head,*tail;
} udp147;
static udp147 sockets147[64];
static lock142 network_lock147;
static unsigned startup_count147,socket_generation147;
static unsigned port_cursor147;
static int access_wsa147(const void *p,unsigned n,unsigned mode){
 return !n||(p&&!sys8(W8_SYS_ACCESS,(uintptr_t)p,n,mode,0,0));
}
static int MS f_WSAGetLastError(void){return (int)f_GetLastError();}
static void MS f_WSASetLastError(int error){last8((unsigned)error);}
static int MS f_WSAStartup(uint16_t version,wsa_info147 *out){
 if(version!=0x202)return 10092;
 if(!access_wsa147(out,sizeof(*out),2))return 10014;
 lock_enter142(&network_lock147);
 if(startup_count147==UINT32_MAX){lock_leave142(&network_lock147);return 10067;}
 ++startup_count147;
 lock_leave142(&network_lock147);
 memset(out,0,sizeof(*out));out->version=out->high=0x202;
 copy8(out->description,"Engacer IPv4 TCP and local UDP",sizeof(out->description));
 copy8(out->status,"Outbound TCP and loopback",sizeof(out->status));
 return 0;
}
static int finish_udp147(unsigned,int);
static int loop147(unsigned op,HANDLE handle,uint64_t arg,uint64_t n,unsigned peek){
 return (int)(int64_t)sys8(W8_SYS_LOOP_STREAM147,op,handle,arg,n,peek);
}
static int loop_result147(int result){
 return finish_udp147(result<0?(unsigned)-result:0,result);
}
static void release_udp147(udp147 *s){
 if(s->stream)loop147(LOOP_CLOSE147,s->handle,0,0,0);
 while(s->head){datagram147 *packet=s->head;s->head=packet->next;free8(packet);}
 memset(s,0,sizeof(*s));
}
static int finish_udp147(unsigned error,int value){
 lock_leave142(&network_lock147);
 if(error){last8(error);return -1;}
 return value;
}
static int MS f_WSACleanup(void){
 lock_enter142(&network_lock147);
 if(!startup_count147)return finish_udp147(10093,0);
 if(!--startup_count147)for(unsigned i=0;i<64;i++)release_udp147(sockets147+i);
 return finish_udp147(0,0);
}
static HANDLE MS f_WSASocketW(int family,int type,int protocol,void *info,unsigned group,unsigned flags){
 if(group||info||(flags&~129u)){last8(10045);return UINT64_MAX;}
 lock_enter142(&network_lock147);
 unsigned error=!startup_count147?10093:family!=2?10047:(type!=1&&type!=2)?10044:protocol&&protocol!=(type==1?6:17)?10043:0;
 if(!error&&socket_generation147!=UINT32_MAX){
  for(unsigned i=0;i<64;i++)if(!sockets147[i].handle){
   HANDLE h=UINT64_C(0x9357000000000000)|((uint64_t)++socket_generation147<<6)|i;
   if(type==1){
    int result=loop147(LOOP_NEW147,h,0,0,0);
    if(result<0){loop_result147(result);return UINT64_MAX;}
    sockets147[i].stream=1;
   }
   sockets147[i].overlapped=flags&1;
   sockets147[i].handle=h;
   lock_leave142(&network_lock147);return h;
  }
 }
 finish_udp147(error?error:10055,0);return UINT64_MAX;
}
static HANDLE MS f_socket(int family,int type,int protocol){
 return f_WSASocketW(family,type,protocol,0,0,1);
}
static udp147 *acquire_udp147(HANDLE handle){
 lock_enter142(&network_lock147);
 udp147 *s=sockets147+(handle&63);
 if(handle&&s->handle==handle)return s;
 finish_udp147(startup_count147?10038:10093,0);return 0;
}
static int MS f_closesocket(HANDLE h){
 udp147 *s=acquire_udp147(h);if(!s)return -1;
 release_udp147(s);return finish_udp147(0,0);
}
static udp147 *find_udp147(uint16_t port){
 for(unsigned i=0;i<64;i++)if(sockets147[i].handle&&sockets147[i].port==port)return sockets147+i;
 return 0;
}
static uint16_t ephemeral147(void){
 uint16_t port;
 do{port=__builtin_bswap16((uint16_t)(49152+(port_cursor147++&16383)));}while(find_udp147(port));
 return port;
}
static int MS f_bind(HANDLE h,const endpoint147 *addr,int size){
 udp147 *s=acquire_udp147(h);if(!s)return -1;
 if(s->port)return finish_udp147(10022,0);
 if(size<16||!access_wsa147(addr,16,1))return finish_udp147(10014,0);
 if(addr->family!=2)return finish_udp147(10047,0);
 if(s->stream){
  if(addr->address&&addr->address!=0x0100007f)return finish_udp147(10049,0);
  return loop_result147(loop147(LOOP_BIND147,h,addr->port,addr->address,0));
 }
 if(addr->address!=0x0100007f)return finish_udp147(10049,0);
 if(addr->port&&find_udp147(addr->port))return finish_udp147(10048,0);
 s->port=addr->port?addr->port:ephemeral147();
 return finish_udp147(0,0);
}
static int MS f_getsockname(HANDLE h,endpoint147 *addr,int *size){
 udp147 *s=acquire_udp147(h);if(!s)return -1;
 int port=s->stream?loop147(LOOP_LOCAL147,h,0,0,0):(int)s->port;
 if(port<=0)return finish_udp147(10022,0);
 if(!access_wsa147(size,4,3)||*size<16||!access_wsa147(addr,16,2))return finish_udp147(10014,0);
 *addr=(endpoint147){.family=2,.port=(uint16_t)port,.address=0x0100007f};*size=16;
 if(s->stream)return loop_result147(loop147(LOOP_ADDRESS147,h,(uintptr_t)&addr->address,0,0));
 return finish_udp147(0,0);
}
static int MS f_ioctlsocket(HANDLE h,unsigned op,unsigned *value){
 udp147 *s=acquire_udp147(h);if(!s)return -1;
 if(op==0x4004667fu){
  if(!access_wsa147(value,4,2))return finish_udp147(10014,0);
  int bytes=s->stream?loop147(LOOP_AVAILABLE36,h,0,0,0):(s->head?(int)s->head->size:0);
  if(bytes<0)return finish_udp147((unsigned)-bytes,0);
  *value=(unsigned)bytes;return finish_udp147(0,0);
 }
 if(op!=0x8004667eu)return finish_udp147(10045,0);
 if(!access_wsa147(value,4,1))return finish_udp147(10014,0);
 s->nonblocking=*value!=0;return finish_udp147(0,0);
}
static int MS f_sendto(HANDLE h,const void *data,int n,int flags,const endpoint147 *addr,int size){
 udp147 *s=acquire_udp147(h);if(!s)return -1;
 if(flags||s->stream)return finish_udp147(10045,0);
 if(n<0||n>65507)return finish_udp147(10040,0);
 if(size<16||!access_wsa147(addr,16,1)||!access_wsa147(data,(unsigned)n,1))return finish_udp147(10014,0);
 if(addr->family!=2)return finish_udp147(10047,0);
 if(addr->address!=0x0100007f)return finish_udp147(10051,0);
 if(!addr->port)return finish_udp147(10049,0);
 udp147 *target=find_udp147(addr->port);
 if(!target)return finish_udp147(10061,0);
 if(target->queued+sizeof(datagram147)+n>1024*1024)return finish_udp147(10055,0);
 datagram147 *pkt=alloc8(sizeof(*pkt)+(unsigned)n);
 if(!pkt)return finish_udp147(10055,0);
 if(!s->port)s->port=ephemeral147();
 pkt->origin=(endpoint147){.family=2,.port=s->port,.address=0x0100007f};
 pkt->next=0;pkt->size=(unsigned)n;
 if(n)memcpy(pkt->data,data,(unsigned)n);
 if(target->tail)target->tail->next=pkt;else target->head=pkt;
 target->tail=pkt;target->queued+=sizeof(*pkt)+pkt->size;
 return finish_udp147(0,n);
}
static int MS f_recvfrom(HANDLE h,void *data,int n,int flags,endpoint147 *addr,int *size){
 for(;;){
  udp147 *s=acquire_udp147(h);if(!s)return -1;
  if(s->stream||(flags&~2))return finish_udp147(10045,0);
  if(!s->port||n<0)return finish_udp147(10022,0);
  if(!access_wsa147(data,(unsigned)n,2)||(addr&&(!access_wsa147(size,4,3)||*size<16||!access_wsa147(addr,16,2))))
   return finish_udp147(10014,0);
  datagram147 *pkt=s->head;
  if(!pkt){
   if(s->nonblocking)return finish_udp147(10035,0);
   lock_leave142(&network_lock147);
   sys8(W8_SYS_SLEEP,10,0,0,0,0);continue;
  }
  unsigned count=pkt->size,error=count>(unsigned)n?10040:0;
  if(count&&n)memcpy(data,pkt->data,error?(unsigned)n:count);
  if(addr){*addr=pkt->origin;*size=16;}
  if(!(flags&2)){
   s->head=pkt->next;if(!s->head)s->tail=0;
   s->queued-=sizeof(*pkt)+count;free8(pkt);
  }
  return finish_udp147(error,(int)count);
 }
}
