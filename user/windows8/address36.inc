/* Per-process FIFO. Compare again under the enqueue lock so that a
 * store followed by a wake cannot slip between compare and registration.
 * The waiting thread owns its event until it unlinks under the same lock. */
typedef struct address_wait36 {
 struct address_wait36 *next;
 const volatile void *address;
 HANDLE event;
 int notified;
} address_wait36;
static address_wait36 *address_head36;
static lock142 address_lock36;
static int address_diff36(const volatile void *p,const void *compare,uint64_t size){
 uint64_t expected=0;
 __builtin_memcpy(&expected,compare,size);
 switch(size){
 case 1:return __atomic_load_n((const volatile uint8_t*)p,__ATOMIC_ACQUIRE)!=expected;
 case 2:return __atomic_load_n((const volatile uint16_t*)p,__ATOMIC_ACQUIRE)!=expected;
 case 4:return __atomic_load_n((const volatile uint32_t*)p,__ATOMIC_ACQUIRE)!=expected;
 default:return __atomic_load_n((const volatile uint64_t*)p,__ATOMIC_ACQUIRE)!=expected;
 }
}
static int MS wait_address36(const volatile void *p,const void *compare,uint64_t size,unsigned ms){
 if(size!=1&&size!=2&&size!=4&&size!=8){last8(87);return 0;}
 if(sys8(W8_SYS_ACCESS,(uintptr_t)p,size,1,0,0)||
    sys8(W8_SYS_ACCESS,(uintptr_t)compare,size,1,0,0)){last8(998);return 0;}
 if(address_diff36(p,compare,size))return 1;
 if(!ms){last8(1460);return 0;}
 unsigned saved=f_GetLastError();
 address_wait36 node={0,p,f_CreateEventW(0,0,0,0),0};
 if(!node.event)return 0;
 lock_enter142(&address_lock36);
 if(address_diff36(p,compare,size)){
  lock_leave142(&address_lock36);
  f_CloseHandle(node.event);last8(saved);return 1;
 }
 address_wait36 **link=&address_head36;
 while(*link)link=&(*link)->next;
 *link=&node;
 lock_leave142(&address_lock36);
 unsigned result=f_WaitForSingleObject(node.event,ms);
 unsigned error=f_GetLastError();
 lock_enter142(&address_lock36);
 link=&address_head36;
 while(*link!=&node)link=&(*link)->next;
 *link=node.next;
 lock_leave142(&address_lock36);
 f_CloseHandle(node.event);
 if(!result||(result==258&&node.notified)){last8(saved);return 1;}
 last8(result==258?1460:error);return 0;
}
static void notify_address36(const void *p,int all){
 unsigned saved=f_GetLastError();
 lock_enter142(&address_lock36);
 for(address_wait36 *w=address_head36;w;w=w->next){
  if(w->address!=p||w->notified)continue;
  if(f_SetEvent(w->event)){
   w->notified=1;
   if(!all)break;
  }
 }
 lock_leave142(&address_lock36);
 last8(saved);
}
static void MS wake_one36(const void *p){notify_address36(p,0);}
static void MS wake_all36(const void *p){notify_address36(p,1);}
