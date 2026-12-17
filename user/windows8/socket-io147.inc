/* Completion-port backed local stream I/O. */
typedef struct {
 unsigned flags[5],provider[4],catalog,chain[8];
 int version,family,max_addr,min_addr,type,protocol,offset,order,security;
 unsigned maximum,reserved;
 WCHAR name[256];
} socket_info147;
_Static_assert(sizeof(socket_info147)==628,"Win64 WSAPROTOCOL_INFOW layout");
static int MS f_WSAEnumProtocolsW(const int *filter,socket_info147 *out,unsigned *bytes){
 if(!access_wsa147(bytes,4,3))return loop_result_unlocked147(-10014);
 unsigned selected=filter?0:3;
 if(filter)for(unsigned i=0;;i++){
  if(i>=256||!access_wsa147(filter+i,4,1))return loop_result_unlocked147(-10014);
  if(!filter[i])break;
  if(filter[i]==6)selected|=1;
  if(filter[i]==17)selected|=2;
 }
 unsigned count=(selected&1)+(selected>>1),capacity=*bytes;
 *bytes=count*sizeof(*out);
 if(capacity<*bytes)return loop_result_unlocked147(-10055);
 if(!access_wsa147(out,*bytes,2))return loop_result_unlocked147(-10014);
 for(unsigned i=0;i<2;i++)if(selected&(1u<<i)){
  *out=(socket_info147){.flags={i?9u:0x26u},.provider={0x393e2d79,0x48367212,0xc3359382,0x48306742},
   .catalog=i+1,.chain={1,i+1},.version=2,.family=2,.max_addr=16,.min_addr=16,
   .type=i+1,.protocol=i?17:6,.maximum=i?65507:0};
  widecopy8(out->name,i?u"Engacer private UDP":u"Engacer local stream",256);out++;
 }
 return (int)count;
}
static int MS f_getsockopt(HANDLE h,int level,int name,void *out,int *bytes){
 if(level!=65535||(name!=0x2005&&name!=0x1008))return loop_result_unlocked147(-10042);
 udp147 *s=acquire_udp147(h);if(!s)return -1;
 unsigned stream=s->stream;
 lock_leave142(&network_lock147);
 int required=name==0x1008?4:(int)sizeof(socket_info147);
 if(!access_wsa147(bytes,4,3)||*bytes<required||!access_wsa147(out,required,2))return loop_result_unlocked147(-10014);
 if(name==0x1008)*(int*)out=stream?1:2;
 else{
  int filter[2]={stream?6:17,0};
  unsigned n=sizeof(socket_info147);
  if(f_WSAEnumProtocolsW(filter,out,&n)!=1)return -1;
 }
 *bytes=required;
 return 0;
}
typedef struct {unsigned size;void *data;} wsa_buf147;
typedef struct pending_io147 {
 struct pending_io147 *next;
 HANDLE h,accepted,port,key;
 overlapped143 *overlap;
 void *data;
 unsigned length,op,local,remote,canceled;
} pending_io147;
static pending_io147 *pending_head147;
static lock142 pending_lock147;
static int try_io147(pending_io147 *p){
 if(p->canceled){
  if(p->op==LOOP_CONNECT147)loop147(LOOP_CANCEL_CONNECT147,p->h,0,0,0);
  return -995;
 }
 if(p->op==LOOP_CONNECT147)return loop147(LOOP_CONNECT147,p->h,p->length,p->remote,0);
 if(p->op!=LOOP_ACCEPT147)return loop147(p->op,p->h,(uintptr_t)p->data,p->length,0);
 int result=loop147(LOOP_ACCEPT147,p->h,p->accepted,0,0);
 if(result<0)return result;
 uint8_t *base=p->data;
 int local=loop147(LOOP_LOCAL147,p->accepted,0,0,0),remote=loop147(LOOP_PEER147,p->accepted,0,0,0);
 if(local<0||remote<0)return -995;
 endpoint147 a={.family=2,.port=(uint16_t)local,.address=0x0100007f};
 memcpy(base+16,&a,16);a.port=(uint16_t)remote;memcpy(base+p->local+16,&a,16);
 return 0;
}
static void finish_io147(pending_io147 *p,int result){
 unsigned n=result<0?0:(unsigned)result;
 uintptr_t status=0;
 if(result<0)switch(-result){
  case 995:status=0xc0000120u;break;
  case 10061:status=0xc0000236u;break;
  case 10060:status=0xc00000b5u;break;
  case 10054:status=0xc000020du;break;
  case 10051:status=0xc000023cu;break;
  default:status=0xc0000001u;break;
 }
 p->overlap->high=n;
 __atomic_store_n(&p->overlap->internal,status,__ATOMIC_RELEASE);
 if(p->overlap->event)f_SetEvent(p->overlap->event&~UINT64_C(1));
 if(p->port&&!(p->overlap->event&1))queue_io147(p->port,n,p->key,(uintptr_t)p->overlap,status);
}
static unsigned MS io_worker147(void *arg){
 (void)arg;
 for(;;){
  lock_enter142(&pending_lock147);
  pending_io147 **link=&pending_head147;
  while(*link){
   pending_io147 *p=*link;
   int result=try_io147(p);
   if(result==-10035){link=&p->next;continue;}
   *link=p->next;finish_io147(p,result);free8(p);
  }
  unsigned done=!pending_head147;
  lock_leave142(&pending_lock147);
  if(done)return 0;
  sys8(W8_SYS_SLEEP,10,0,0,0,0);
 }
}
static int cancel_socket147(HANDLE h,const overlapped143 *ov){
 unsigned canceled=0;
 lock_enter142(&pending_lock147);
 for(pending_io147 *p=pending_head147;p;p=p->next)
  if(p->h==h&&(!ov||p->overlap==ov))p->canceled=canceled=1;
 lock_leave142(&pending_lock147);
 if(!canceled)last8(1168);
 return canceled;
}
static int MS f_SetFileCompletionNotificationModes(HANDLE h,unsigned char flags){
 if(flags&~3u){last8(87);return 0;}
 udp147 *s=acquire_udp147(h);
 if(!s){last8(6);return 0;}
 if(!s->stream||!s->overlapped||!s->completion){finish_udp147(50,0);return 0;}
 /* Sockets have no implicit file event. The low bit suppresses completion
  * packets for synchronous success only. Pending I/O always posts. */
 s->completion_modes|=flags;
 lock_leave142(&network_lock147);return 1;
}
static int submit_io147(pending_io147 *p,unsigned *sent){
 if(!access_wsa147(p->overlap,sizeof(*p->overlap),3)||(sent&&!access_wsa147(sent,4,2)))return loop_result_unlocked147(-10014);
 udp147 *s=acquire_udp147(p->h);if(!s)return -1;
 if(!s->stream||!s->overlapped)return finish_udp147(10045,0);
 unsigned modes=s->completion_modes;
 p->port=s->completion;p->key=s->key;
 lock_leave142(&network_lock147);
 lock_enter142(&pending_lock147);
 int result=try_io147(p);
 if(result>=0){
  if(modes&1)p->port=0;
  if(sent)*sent=(unsigned)result;
  finish_io147(p,result);result=0;
 }else if(result==-10035){
  pending_io147 *q=alloc8(sizeof(*q));
  if(!q)result=-10055;
  else{
   *q=*p;q->overlap->internal=0x103;q->overlap->high=0;
   pending_io147 **link=&pending_head147;
   while(*link)link=&(*link)->next;
   *link=q;result=-997;
   if(pending_head147==q){
    HANDLE worker=f_CreateThread(0,0,(uintptr_t)io_worker147,0,0,0);
    if(worker)f_CloseHandle(worker);
    else{pending_head147=0;free8(q);result=-10055;}
   }
  }
 }
 lock_leave142(&pending_lock147);
 return loop_result_unlocked147(result);
}
static int MS f_ConnectEx(HANDLE h,const endpoint147 *addr,int size,void *data,unsigned length,unsigned *sent,overlapped143 *ov){
 (void)data;
 if(length){last8(10045);return 0;}
 if(size<16||!access_wsa147(addr,16,1)){last8(10014);return 0;}
 if(addr->family!=2){last8(10047);return 0;}
 pending_io147 p={.h=h,.op=LOOP_CONNECT147,.overlap=ov,.length=addr->port,.remote=addr->address};
 return !submit_io147(&p,sent);
}
static int MS f_WSAIoctl(HANDLE h,unsigned op,const void *input,unsigned in_size,void *output,unsigned out_size,
 unsigned *done,overlapped143 *ov,void *callback){
 static const uint8_t connect_id[16]={0xb9,0x07,0xa2,0x25,0xf3,0xdd,0x60,0x46,0x8e,0xe9,0x76,0xe5,0x8c,0x74,0x06,0x3e};
 udp147 *s=acquire_udp147(h);if(!s)return -1;
 if(op!=0xc8000006u||!s->stream||ov||callback)return finish_udp147(10045,0);
 if(in_size!=16||out_size<8||!access_wsa147(input,16,1)||!access_wsa147(output,8,2)||!access_wsa147(done,4,2))
  return finish_udp147(10014,0);
 if(memcmp(input,connect_id,16))return finish_udp147(10045,0);
 *(uintptr_t *)output=(uintptr_t)&f_ConnectEx;*done=8;
 return finish_udp147(0,0);
}
static int MS f_AcceptEx(HANDLE listener,HANDLE connection,void *buffer,unsigned read,
 unsigned local,unsigned remote,unsigned *received,overlapped143 *ov){
 if(read||local<32||remote<32||local>65536||remote>65536||!access_wsa147(buffer,local+remote,2)){
  last8(10022);return 0;
 }
 pending_io147 p={.h=listener,.accepted=connection,.op=LOOP_ACCEPT147,.overlap=ov,.data=buffer,.local=local,.remote=remote};
 return !submit_io147(&p,received);
}
static void MS f_GetAcceptExSockaddrs(void *buffer,unsigned read,unsigned local,unsigned remote,
 endpoint147 **a,int *alen,endpoint147 **b,int *blen){
 if(read||local<32||remote<32||local>65536||remote>65536||!access_wsa147(buffer,local+remote,1)||
    !access_wsa147(a,8,2)||!access_wsa147(b,8,2)||!access_wsa147(alen,4,2)||!access_wsa147(blen,4,2)){
  last8(10022);return;
 }
 *a=(void*)((uint8_t*)buffer+16);*b=(void*)((uint8_t*)buffer+local+16);*alen=*blen=16;
}
static int MS f_setsockopt(HANDLE h,int level,int name,const void *data,int n){
 if(level==65535&&name==0x7010){
  /* ConnectEx already associates both endpoints. Accept empty context or the socket itself. */
  if(n){
   if(n!=(int)sizeof(HANDLE))return loop_result_unlocked147(-10022);
   if(!access_wsa147(data,sizeof(HANDLE),1))return loop_result_unlocked147(-10014);
   if(*(const HANDLE*)data!=h)return loop_result_unlocked147(-10022);
  }
  if(loop147(LOOP_LOCAL147,h,0,0,0)>0&&loop147(LOOP_PEER147,h,0,0,0)>0)return 0;
  return loop_result_unlocked147(-10057);
 }
 if(level!=65535||name!=0x700b||n!=8)return loop_result_unlocked147(-10042);
 if(!access_wsa147(data,8,1))return loop_result_unlocked147(-10014);
 int port=loop147(LOOP_LOCAL147,h,0,0,0);
 if(port<=0||loop147(LOOP_PEER147,h,0,0,0)<=0||port!=loop147(LOOP_LOCAL147,*(const HANDLE*)data,0,0,0))
  return loop_result_unlocked147(-10022);
 /* Accepted sockets already inherit the listening endpoint at dequeue. */
 return 0;
}
static int transfer_io147(HANDLE h,const wsa_buf147 *buffers,unsigned count,unsigned *done,unsigned flags,
 overlapped143 *ov,void *callback,unsigned op){
 if(count!=1||flags||callback)return loop_result_unlocked147(-10045);
 if(!access_wsa147(buffers,sizeof(*buffers),1))return loop_result_unlocked147(-10014);
 if(!ov){
  if(!access_wsa147(done,4,2))return loop_result_unlocked147(-10014);
  int result=stream_operation147(h,op,(uintptr_t)buffers->data,buffers->size,0);
  if(result<0)return -1;
  *done=(unsigned)result;return 0;
 }
 pending_io147 p={.h=h,.op=op,.overlap=ov,.data=buffers->data,.length=buffers->size};
 return submit_io147(&p,done);
}
static int MS f_WSASend(HANDLE h,const wsa_buf147 *buffers,unsigned count,unsigned *done,unsigned flags,overlapped143 *ov,void *callback){
 return transfer_io147(h,buffers,count,done,flags,ov,callback,LOOP_SEND147);
}
static int MS f_WSARecv(HANDLE h,const wsa_buf147 *buffers,unsigned count,unsigned *done,unsigned *flags,overlapped143 *ov,void *callback){
 if(!access_wsa147(flags,4,3))return loop_result_unlocked147(-10014);
 return transfer_io147(h,buffers,count,done,*flags,ov,callback,LOOP_READ147);
}
static int MS f_WSAGetOverlappedResult(HANDLE h,overlapped143 *ov,unsigned *done,int wait,unsigned *flags){
 if(!access_wsa147(ov,sizeof(*ov),1)||!access_wsa147(done,4,2)||!access_wsa147(flags,4,2)){
  last8(10014);return 0;
 }
 if(!acquire_udp147(h))return 0;
 lock_leave142(&network_lock147);
 while(__atomic_load_n(&ov->internal,__ATOMIC_ACQUIRE)==0x103){
  if(!wait){last8(996);return 0;}
  sys8(W8_SYS_SLEEP,10,0,0,0,0);
 }
 if(ov->internal){last8(completion_error147(ov->internal));return 0;}
 *done=(unsigned)ov->high;*flags=0;return 1;
}
