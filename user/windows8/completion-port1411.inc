typedef struct completion_packet1411 {
 struct completion_packet1411 *next;
 uintptr_t key,overlapped;
 unsigned bytes;
} completion_packet1411;

typedef struct {
 HANDLE handle,event;
 unsigned waiters;
 completion_packet1411 *head,*tail;
} completion_port1411;

#define IOCP_TAG1411 UINT64_C(0x494f000000000000)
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

static int MS f_PostQueuedCompletionStatus(HANDLE handle,unsigned bytes,uintptr_t key,uintptr_t overlapped){
 completion_packet1411 *packet=alloc8(sizeof(*packet));
 if(!packet){last8(8);return 0;}
 *packet=(completion_packet1411){.key=key,.overlapped=overlapped,.bytes=bytes};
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
  unsigned result=f_WaitForSingleObject(port->event,remaining);
  lock_enter142(&iocp_lock1411);
  if(result==UINT32_MAX){error=6;break;}
 }
 if(!port->handle)error=735;
 completion_packet1411 *packet=error?0:port->head;
 if(packet){
  port->head=packet->next;
  if(!port->head){port->tail=0;f_ResetEvent(port->event);}
 }
 --port->waiters;
 iocp_release1411(port);
 lock_leave142(&iocp_lock1411);
 if(error){last8(error);return 0;}
 *bytes=packet->bytes;
 *key=packet->key;
 *overlapped=packet->overlapped;
 free8(packet);
 return 1;
}
