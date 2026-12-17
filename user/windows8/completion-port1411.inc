typedef struct completion_packet1411 {
 struct completion_packet1411 *next;
 uintptr_t key,overlapped,status;
 unsigned bytes;
} completion_packet1411;

typedef struct {
 HANDLE handle,event;
 unsigned waiters;
 completion_packet1411 *head,*tail;
} completion_port1411;

#define IOCP_TAG1411 UINT64_C(0x894f000000000000)
_Static_assert((IOCP_TAG1411>>62)!=1,"Completion ports must not enter USB dispatch");
static lock142 iocp_lock1411;
static completion_port1411 iocp_ports1411[32];
static unsigned iocp_generation1411;

static int iocp_handle1411(HANDLE handle){
 return (handle&UINT64_C(0xffff000000000000))==IOCP_TAG1411;
}

static completion_port1411 *iocp_find1411(HANDLE handle){
 if(!iocp_handle1411(handle))return 0;
 completion_port1411 *port=iocp_ports1411+(handle&31);
 return port->handle==handle?port:0;
}

static void iocp_release1411(completion_port1411 *port){
 if(port->handle||port->waiters)return;
 f_CloseHandle(port->event);
 port->event=0;
}

static int iocp_close1411(HANDLE handle){
 lock_enter142(&iocp_lock1411);
 completion_port1411 *port=iocp_find1411(handle);
 if(!port){lock_leave142(&iocp_lock1411);last8(6);return 0;}
 port->handle=0;
 f_SetEvent(port->event);
 completion_packet1411 *packet=port->head;
 port->head=port->tail=0;
 iocp_release1411(port);
 lock_leave142(&iocp_lock1411);
 while(packet){
  completion_packet1411 *next=packet->next;
  free8(packet);
  packet=next;
 }
 return 1;
}

static HANDLE MS f_CreateIoCompletionPort(HANDLE file,HANDLE existing,uintptr_t key,unsigned concurrency){
 (void)key;
 (void)concurrency;
 if(file!=UINT64_MAX&&existing)return associate_socket147(file,existing,key);
 if(file!=UINT64_MAX||existing){last8(file==UINT64_MAX?87:50);return 0;}
 HANDLE event=f_CreateEventW(0,1,0,0);
 if(!event)return 0;
 lock_enter142(&iocp_lock1411);
 unsigned slot=0;
 while(slot<32&&iocp_ports1411[slot].event)++slot;
 if(slot==32||iocp_generation1411==UINT32_MAX){
  lock_leave142(&iocp_lock1411);
  f_CloseHandle(event);
  last8(8);
  return 0;
 }
 HANDLE handle=IOCP_TAG1411|((uint64_t)++iocp_generation1411<<5)|slot;
 iocp_ports1411[slot]=(completion_port1411){.handle=handle,.event=event};
 lock_leave142(&iocp_lock1411);
 return handle;
}

static int queue_io147(HANDLE handle,unsigned bytes,uintptr_t key,uintptr_t overlapped,uintptr_t status){
 completion_packet1411 *packet=alloc8(sizeof(*packet));
 if(!packet){last8(8);return 0;}
 *packet=(completion_packet1411){.key=key,.overlapped=overlapped,.bytes=bytes,.status=status};
 lock_enter142(&iocp_lock1411);
 completion_port1411 *port=iocp_find1411(handle);
 if(!port){lock_leave142(&iocp_lock1411);free8(packet);last8(6);return 0;}
 if(port->tail)port->tail->next=packet;
 else port->head=packet;
 port->tail=packet;
 f_SetEvent(port->event);
 lock_leave142(&iocp_lock1411);
 return 1;
}

static int MS f_PostQueuedCompletionStatus(HANDLE handle,unsigned bytes,uintptr_t key,uintptr_t overlapped){
 return queue_io147(handle,bytes,key,overlapped,0);
}
typedef struct {
 uintptr_t key,overlapped,internal;
 unsigned bytes;
} completion_entry1411;
_Static_assert(sizeof(completion_entry1411)==32,"Win64 OVERLAPPED_ENTRY");
static int iocp_take1411(HANDLE handle,completion_entry1411 *out,unsigned capacity,
                          unsigned *removed,unsigned timeout,int alertable){
 *removed=0;
 uint64_t start=f_GetTickCount64();
 lock_enter142(&iocp_lock1411);
 completion_port1411 *port=iocp_find1411(handle);
 if(!port){lock_leave142(&iocp_lock1411);last8(6);return 0;}
 ++port->waiters;
 unsigned error=0;
 while(port->handle&&!port->head){
  uint64_t elapsed=f_GetTickCount64()-start;
  if(timeout!=UINT32_MAX&&elapsed>=timeout){error=258;break;}
  unsigned remaining=timeout==UINT32_MAX?timeout:timeout-(unsigned)elapsed;
  lock_leave142(&iocp_lock1411);
  unsigned result=f_WaitForSingleObjectEx(port->event,remaining,alertable);
  lock_enter142(&iocp_lock1411);
  if(result==192){error=192;break;}
  if(result==UINT32_MAX){error=6;break;}
 }
 if(!port->handle)error=735;
 completion_packet1411 *first=error?0:port->head,*last=first;
 unsigned count=0;
 if(first){
  count=1;
  while(count<capacity&&last->next){last=last->next;++count;}
  port->head=last->next;
  last->next=0;
  if(!port->head){port->tail=0;f_ResetEvent(port->event);}
 }
 --port->waiters;
 iocp_release1411(port);
 lock_leave142(&iocp_lock1411);
 if(error){last8(error);return 0;}
 for(unsigned i=0;i<count;++i){
  completion_packet1411 *packet=first;
  first=first->next;
  out[i]=(completion_entry1411){packet->key,packet->overlapped,packet->status,packet->bytes};
  free8(packet);
 }
 *removed=count;
 return 1;
}

static int MS f_GetQueuedCompletionStatusEx(HANDLE handle,completion_entry1411 *out,unsigned capacity,
                                             unsigned *removed,unsigned timeout,int alertable){
 if(!out||!removed||!capacity){last8(87);return 0;}
 if(sys8(W8_SYS_ACCESS,(uintptr_t)out,(uint64_t)capacity*sizeof(*out),2,0,0)||
    sys8(W8_SYS_ACCESS,(uintptr_t)removed,sizeof(*removed),2,0,0)){
  last8(998);return 0;
 }
 return iocp_take1411(handle,out,capacity,removed,timeout,alertable);
}

static unsigned completion_error147(uintptr_t status){
 switch((uint32_t)status){
  case 0xc0000236u:return 10061;
  case 0xc00000b5u:return 10060;
  case 0xc000020du:return 10054;
  case 0xc000023cu:return 10051;
  default:return f_RtlNtStatusToDosError((uint32_t)status);
 }
}
static int MS f_GetQueuedCompletionStatus(HANDLE handle,unsigned *bytes,uintptr_t *key,
                                           uintptr_t *overlapped,unsigned timeout){
 if(!bytes||!key||!overlapped){last8(87);return 0;}
 if(sys8(W8_SYS_ACCESS,(uintptr_t)bytes,sizeof(*bytes),2,0,0)||
    sys8(W8_SYS_ACCESS,(uintptr_t)key,sizeof(*key),2,0,0)||
    sys8(W8_SYS_ACCESS,(uintptr_t)overlapped,sizeof(*overlapped),2,0,0)){
  last8(998);
  return 0;
 }
 *overlapped=0;
 completion_entry1411 entry;
 unsigned removed;
 if(!iocp_take1411(handle,&entry,1,&removed,timeout,0))return 0;
 *bytes=entry.bytes;
 *key=entry.key;
 *overlapped=entry.overlapped;
 if(entry.internal){last8(completion_error147(entry.internal));return 0;}
 return 1;
}
