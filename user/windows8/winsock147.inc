/* Winsock 2.2 subset. The loopback namespace is process-private.
 * External endpoints and unsupported protocols fail explicitly. */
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
 unsigned nonblocking,queued;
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
 copy8(out->description,"Engacer process-local IPv4 UDP",sizeof(out->description));
 copy8(out->status,"Loopback only",sizeof(out->status));
 return 0;
}
static void release_udp147(udp147 *s){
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
static HANDLE MS f_socket(int family,int type,int protocol){
 lock_enter142(&network_lock147);
 unsigned error=!startup_count147?10093:family!=2?10047:type!=2?10044:protocol&&protocol!=17?10043:0;
 if(!error&&socket_generation147!=UINT32_MAX){
  for(unsigned i=0;i<64;i++)if(!sockets147[i].handle){
   HANDLE h=UINT64_C(0x9357000000000000)|((uint64_t)++socket_generation147<<6)|i;
   sockets147[i].handle=h;
   lock_leave142(&network_lock147);return h;
  }
 }
 finish_udp147(error?error:10055,0);return UINT64_MAX;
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
 if(addr->address!=0x0100007f)return finish_udp147(10049,0);
 if(addr->port&&find_udp147(addr->port))return finish_udp147(10048,0);
 s->port=addr->port?addr->port:ephemeral147();
 return finish_udp147(0,0);
}
static int MS f_getsockname(HANDLE h,endpoint147 *addr,int *size){
 udp147 *s=acquire_udp147(h);if(!s)return -1;
 if(!s->port)return finish_udp147(10022,0);
 if(!access_wsa147(size,4,3)||*size<16||!access_wsa147(addr,16,2))return finish_udp147(10014,0);
 *addr=(endpoint147){.family=2,.port=s->port,.address=0x0100007f};*size=16;
 return finish_udp147(0,0);
}
static int MS f_ioctlsocket(HANDLE h,unsigned op,unsigned *value){
 udp147 *s=acquire_udp147(h);if(!s)return -1;
 if(op!=0x8004667eu)return finish_udp147(10045,0);
 if(!access_wsa147(value,4,1))return finish_udp147(10014,0);
 s->nonblocking=*value!=0;return finish_udp147(0,0);
}
static int MS f_sendto(HANDLE h,const void *data,int n,int flags,const endpoint147 *addr,int size){
 udp147 *s=acquire_udp147(h);if(!s)return -1;
 if(flags)return finish_udp147(10045,0);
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
  if(flags&~2)return finish_udp147(10045,0);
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
