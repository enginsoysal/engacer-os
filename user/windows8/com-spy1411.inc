/* Registrations belong to the calling thread, independently of its apartment. */
typedef struct {
 uint64_t cookie;
 void *interface;
} initialize_spy1411;
typedef struct {
 unsigned depth;
 initialize_spy1411 entries[8];
} initialize_spy_thread1411;
static initialize_spy_thread1411 initialize_spies1411[16];
static uint64_t initialize_spy_cookie1411;

static const void *const *spy_methods1411(void *object){
 return *(const void *const **)object;
}
static void spy_release1411(void *object){
 ((unsigned (MS *)(void *))spy_methods1411(object)[2])(object);
}
static void spy_collect1411(initialize_spy_thread1411 *thread){
 if(thread->depth)return;
 for(unsigned i=0;i<8;++i){
  initialize_spy1411 *entry=thread->entries+i;
  if(entry->cookie||!entry->interface)continue;
  void *object=entry->interface;
  entry->interface=0;
  spy_release1411(object);
 }
}
static int MS f_CoRegisterInitializeSpy(void *object,uint64_t *cookie){
 static const uint8_t iid[16]={0x34,0,0,0,0,0,0,0,0xc0,0,0,0,0,0,0,0x46};
 unsigned slot=tid142()&255;
 if(!object||!cookie||slot>=16||thread_cleanup144[slot]||
    sys8(W8_SYS_ACCESS,(uintptr_t)cookie,sizeof(*cookie),2,0,0))
  return (int)0x80070057u;
 *cookie=0;
 void *spy=0;
 int status=((int (MS *)(void *,const void *,void **))spy_methods1411(object)[0])(object,iid,&spy);
 if(status<0)return status;
 if(!spy)return (int)0x80004002u;
 initialize_spy_thread1411 *thread=initialize_spies1411+slot;
 for(unsigned i=0;i<8;++i){
  initialize_spy1411 *entry=thread->entries+i;
  if(entry->interface)continue;
  uint64_t id=__atomic_add_fetch(&initialize_spy_cookie1411,1,__ATOMIC_RELAXED);
  *entry=(initialize_spy1411){id,spy};
  *cookie=id;
  return 0;
 }
 spy_release1411(spy);
 return (int)0x8007000eu;
}
static int MS f_CoRevokeInitializeSpy(uint64_t cookie){
 unsigned slot=tid142()&255;
 if(!cookie||slot>=16)return (int)0x80070057u;
 initialize_spy_thread1411 *thread=initialize_spies1411+slot;
 for(unsigned i=0;i<8;++i){
  if(thread->entries[i].cookie!=cookie)continue;
  thread->entries[i].cookie=0;
  spy_collect1411(thread);
  return 0;
 }
 return (int)0x80070057u;
}
static unsigned spy_begin1411(initialize_spy_thread1411 *thread,void **snapshot){
 ++thread->depth;
 initialize_spy1411 ordered[8];
 unsigned count=0;
 for(unsigned i=0;i<8;++i){
  initialize_spy1411 entry=thread->entries[i];
  if(!entry.cookie)continue;
  unsigned at=count++;
  while(at&&ordered[at-1].cookie>entry.cookie){ordered[at]=ordered[at-1];--at;}
  ordered[at]=entry;
 }
 for(unsigned i=0;i<count;++i)snapshot[i]=ordered[i].interface;
 return count;
}
static void spy_end1411(initialize_spy_thread1411 *thread){
 --thread->depth;
 spy_collect1411(thread);
}
static unsigned apartment_refs1411(void){
 lock_enter142(&apartment_lock144);
 apartment144 *apartment=apartment_find144(tid142());
 unsigned refs=apartment?apartment->count:0;
 lock_leave142(&apartment_lock144);
 return refs;
}
