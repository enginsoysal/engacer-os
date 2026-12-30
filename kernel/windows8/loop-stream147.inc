/* Local stream transport. The Windows scheduler serializes these operations.
 * One page per connected endpoint. A pending accept belongs to the listener.
 * Outbound IPv4 uses a separate TCP channel leased to one endpoint. */
#include <engine/network/tcp.h>
#include <engine/network/network.h>
static uint64_t dns_owner147;
static unsigned dns_ticket147;
typedef struct loop_endpoint147 {
 uint64_t owner,handle,ordinal;
 struct loop_endpoint147 *peer,*listener;
 uint8_t *buffer;
 unsigned used,head,backlog;
 uint16_t port,remote;
 uint32_t destination;
 unsigned connecting,local_only,send_closed,receive_closed;
} loop_endpoint147;
static loop_endpoint147 *loops147,*outbound147;
static uint64_t loop_sequence147;
static unsigned loop_port147;
#define LOOP_COUNT147 (4096/sizeof(loop_endpoint147))
static loop_endpoint147 *loop_new147(uint64_t owner,uint64_t handle){
 for(unsigned i=0;i<LOOP_COUNT147;i++)if(!loops147[i].owner){
  loops147[i]=(loop_endpoint147){.owner=owner,.handle=handle,.ordinal=++loop_sequence147};
  return loops147+i;
 }
 return 0;
}
static void loop_close147(loop_endpoint147 *s){
 if(s==outbound147){
  if(s->connecting||tcp7_app_status()==TCP7_FAILED)tcp7_app_abort();
  else tcp7_app_close();
  outbound147=0;
 }
 if(s->backlog)for(unsigned i=0;i<LOOP_COUNT147;i++)if(loops147[i].listener==s)loop_close147(loops147+i);
 if(s->peer)s->peer->peer=0;
 if(s->buffer)page_free((uintptr_t)s->buffer);
 *s=(loop_endpoint147){0};
}
static void loop_release147(void){
 if(!loops147)return;
 unsigned live=0;
 for(unsigned i=0;i<LOOP_COUNT147;i++){
  if(loops147[i].owner&&loops147[i].owner==input8.process_id)loop_close147(loops147+i);
  if(loops147[i].owner)live++;
 }
 if(!live){page_free((uintptr_t)loops147);loops147=0;}
}
static loop_endpoint147 *loop_find147(uint64_t handle){
 if(handle&&loops147)for(unsigned i=0;i<LOOP_COUNT147;i++)
  if(loops147[i].owner==input8.process_id&&loops147[i].handle==handle)return loops147+i;
 return 0;
}
static loop_endpoint147 *loop_bound147(uint16_t port){
 for(unsigned i=0;i<LOOP_COUNT147;i++)
  if(loops147[i].port==port&&!loops147[i].remote)return loops147+i;
 return 0;
}
static uint16_t loop_ephemeral147(void){
 for(unsigned n=0;n<16384;n++){
  uint16_t port=__builtin_bswap16((uint16_t)(49152+(loop_port147++&16383)));
  unsigned i=0;while(i<LOOP_COUNT147&&loops147[i].port!=port)i++;
  if(i==LOOP_COUNT147)return port;
 }
 return 0;
}
static int outbound_connect147(loop_endpoint147 *s,uint32_t address,uint16_t port){
 if(!port||s->backlog||s->local_only)return -10022;
 if((address&255)==127||!(address&255)||(address&255)>=224)return -10051;
 if(s==outbound147){
  if(!s->connecting||s->destination!=address||s->remote!=port)return -10056;
  unsigned status=tcp7_app_status();
  if(status==TCP7_CONNECTING)return -10035;
  if(status==TCP7_FAILED)return -(int)tcp7_app_error();
  if(status!=TCP7_OPEN&&status!=TCP7_PEER_CLOSED)return -10057;
  s->connecting=0;
  return 0;
 }
 if(s->remote)return -10056;
 if(outbound147)return -10055;
 if(tcp7_app_status()==TCP7_CLOSING||tcp7_app_status()==TCP7_PEER_CLOSED)return -10035;
 if(tcp7_app_connect(__builtin_bswap32(address),__builtin_bswap16(port)))return -10051;
 outbound147=s;s->connecting=1;s->destination=address;s->remote=port;
 s->port=__builtin_bswap16((uint16_t)tcp7_app_port());
 return -10035;
}
static int outbound_io147(unsigned op,uint64_t ptr,uint64_t length,unsigned peek){
 unsigned status=tcp7_app_status(),send=op==LOOP_SEND147;
 if(status==TCP7_FAILED)return -(int)tcp7_app_error();
 if(status!=TCP7_OPEN&&status!=TCP7_PEER_CLOSED)return -10057;
 unsigned n=length>sizeof(io8)?sizeof(io8):(unsigned)length;
 if(!n)return 0;
 if(!user_access142(ptr,n,send?1:2))return -10014;
 if(send){
  if(user8(ptr,io8,n,0))return -10014;
  unsigned written=tcp7_app_write(io8,n);
  return written?(int)written:-10035;
 }
 unsigned got=tcp7_app_read(io8,n,peek);
 if(!got)return status==TCP7_PEER_CLOSED?0:-10035;
 return user8(ptr,io8,got,1)?-10014:(int)got;
}
static int64_t loop_call147(uint64_t op,uint64_t handle,uint64_t arg,uint64_t length,uint64_t peek){
 if(!input8.process_id||(!handle&&op!=LOOP_DNS147)||input8.command!=W8_RUN||installer_authority147())return -10013;
 if(op==LOOP_DNS147){
  char name[254];
  if(!length||length>=sizeof(name))return -11001;
  if(user8(arg,name,length,0))return -10014;
  unsigned label=0;
  for(unsigned i=0;i<length;i++){
   char c=name[i];
   if(c=='.'){if(!label)return -11001;label=0;continue;}
   if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='-'||c=='_')||++label>63)return -11001;
  }
  if(!label)return -11001;
  name[length]=0;
  if(net7_app_resolve(name))return -11002;
  dns_owner147=input8.process_id;
  if(++dns_ticket147>0x7fffffff)dns_ticket147=1;
  return dns_ticket147;
 }
 if(op==LOOP_ANSWER147){
  if(!handle||handle!=dns_ticket147||input8.process_id!=dns_owner147)return -11002;
  uint32_t ip;
  unsigned error=net7_app_answer(&ip);
  if(error)return -(int)error;
  ip=__builtin_bswap32(ip);
  return user8(arg,&ip,4,1)?-10014:0;
 }
 loop_endpoint147 *s=loop_find147(handle);
 if(op==LOOP_NEW147){
  if(s)return -10022;
  if(!loops147){
   loops147=(void*)(uintptr_t)page_alloc();
   if(!loops147)return -10055;
   memset(loops147,0,4096);
  }
  return loop_new147(input8.process_id,handle)?0:-10055;
 }
 if(!s)return -10038;
 /* Local readiness is derived from the actual pending queue and free
  * ring space. External TCP has no readiness or half-close contract yet. */
 if(op==LOOP_AVAILABLE36)return s==outbound147?-10045:(int)s->used;
 if(op==LOOP_READY36){
  if(s==outbound147)return -10045;
  if(s->backlog){
   for(unsigned i=0;i<LOOP_COUNT147;++i)if(loops147[i].listener==s)return 1;
   return 0;
  }
  if(!s->remote)return 0;
  unsigned read=!s->receive_closed&&(s->used||!s->peer||s->peer->send_closed);
  unsigned write=!s->send_closed&&s->peer&&!s->peer->receive_closed&&s->peer->used<4096;
  return read|(write<<1);
 }
 if(op==LOOP_SHUTDOWN36){
  if(arg>2)return -10022;
  if(!s->remote)return -10057;
  if(s==outbound147)return -10045;
  if(arg!=0)s->send_closed=1;
  if(arg!=1)s->receive_closed=1;
  return 0;
 }
 if(op==LOOP_CANCEL_CONNECT147){
  if(s!=outbound147||!s->connecting)return -10022;
  tcp7_app_abort();outbound147=0;
  s->connecting=s->destination=s->remote=s->port=0;
  return 0;
 }
 if(op==LOOP_CLOSE147){loop_close147(s);return 0;}
 if(op==LOOP_ADDRESS147){
  uint32_t ip=s==outbound147?(length?s->destination:__builtin_bswap32(tcp7_app_address())):0x0100007f;
  return user8(arg,&ip,sizeof(ip),1)?-10014:0;
 }
 if(op==LOOP_LOCAL147)return s->port?s->port:-10022;
 if(op==LOOP_PEER147)return s->remote?s->remote:-10057;
 if(op==LOOP_BIND147){
  if(s->port||arg>65535)return -10022;
  if(arg&&loop_bound147((uint16_t)arg))return -10048;
  s->local_only=arg||length;
  s->port=arg?(uint16_t)arg:loop_ephemeral147();
  return s->port?0:-10055;
 }
 if(op==LOOP_LISTEN147){
  if(!s->port||s->remote)return -10022;
  s->backlog=!arg?1:arg>LOOP_COUNT147?LOOP_COUNT147:(unsigned)arg;
  return 0;
 }
 if(op==LOOP_CONNECT147){
  if(length>UINT32_MAX||arg>65535)return -10022;
  if(length&&length!=0x0100007f)return outbound_connect147(s,(uint32_t)length,(uint16_t)arg);
  if(!arg||arg>65535||s->remote||s->backlog)return -10022;
  loop_endpoint147 *listener=loop_bound147((uint16_t)arg);
  if(!listener||!listener->backlog)return -10061;
  unsigned waiting=0;
  for(unsigned i=0;i<LOOP_COUNT147;i++)waiting+=loops147[i].listener==listener;
  if(waiting>=listener->backlog)return -10061;
  if(!s->port)s->port=loop_ephemeral147();
  if(!s->port)return -10055;
  loop_endpoint147 *incoming=loop_new147(listener->owner,0);
  if(!incoming)return -10055;
  incoming->buffer=(void*)(uintptr_t)page_alloc();
  if(!incoming->buffer){loop_close147(incoming);return -10055;}
  s->buffer=(void*)(uintptr_t)page_alloc();
  if(!s->buffer){loop_close147(incoming);return -10055;}
  incoming->listener=listener;incoming->peer=s;s->peer=incoming;
  s->remote=incoming->port=listener->port;incoming->remote=s->port;
  return 0;
 }
 if(op==LOOP_ACCEPT147){
  loop_endpoint147 *target=loop_find147(arg),*pending=0;
  if(!s->backlog||!target||target->port)return -10022;
  for(unsigned i=0;i<LOOP_COUNT147;i++)
   if(loops147[i].listener==s&&(!pending||loops147[i].ordinal<pending->ordinal))pending=loops147+i;
  if(!pending)return -10035;
  *target=*pending;target->handle=arg;target->listener=0;
  if(target->peer)target->peer->peer=target;
  *pending=(loop_endpoint147){0};return 0;
 }
 if(op!=LOOP_SEND147&&op!=LOOP_READ147)return -10045;
 if(!s->remote)return -10057;
 if(s==outbound147)return s->connecting?-10057:outbound_io147(op,arg,length,(unsigned)peek);
 unsigned send=op==LOOP_SEND147;
 loop_endpoint147 *dest=send?s->peer:s;
 if(send?s->send_closed:s->receive_closed)return -10058;
 if(!dest||(send&&dest->receive_closed))return -10054;
 unsigned available=send?4096-dest->used:dest->used;
 if(!available)return !send&&(!s->peer||s->peer->send_closed)?0:-10035;
 unsigned bytes=length<available?(unsigned)length:available;
 if(!bytes)return 0;
 if(!user_access142(arg,bytes,send?1:2))return -10014;
 unsigned pos=(dest->head+(send?dest->used:0))&4095;
 unsigned first=bytes<4096-pos?bytes:4096-pos;
 if(user8(arg,dest->buffer+pos,first,!send)||
    (bytes>first&&user8(arg+first,dest->buffer,bytes-first,!send)))return -10014;
 if(send)dest->used+=bytes;
 else if(!peek){dest->used-=bytes;dest->head=(dest->head+bytes)&4095;}
 return bytes;
}
