/* Inline INIT_ONCE state with process-private kernel parking for waiters. */
enum {once_check=1,once_async=2,once_failed=4,
      once_sync_claim=1,once_published=2,once_async_claim=3,once_tag_mask=3};

static void MS f_InitOnceInitialize(uint64_t *once)
{
 __atomic_store_n(once,0,__ATOMIC_RELAXED);
}

static int MS f_InitOnceBeginInitialize(uint64_t *once,unsigned flags,int *pending,void **out)
{
 if(!once||!pending||(flags&~(once_check|once_async))){last8(87);return 0;}
 const uint64_t claim=flags&once_async?once_async_claim:once_sync_claim;
 for(;;){
  uint64_t state=__atomic_load_n(once,__ATOMIC_ACQUIRE);
  if((state&once_tag_mask)==once_published){
   if(out)*out=(void *)(uintptr_t)(state&~UINT64_C(3));
   *pending=0;
   return 1;
  }
  if(flags&once_check){last8(31);return 0;}
  switch(state){
  case 0:
   if(!__atomic_compare_exchange_n(once,&state,claim,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))continue;
   *pending=1;
   return 1;
  case once_sync_claim:
   if(claim!=once_sync_claim){last8(87);return 0;}
   if((int64_t)sys8(W8_SYS_PARK,(uintptr_t)once,state,UINT32_MAX,0,0)<0){last8(31);return 0;}
   break;
  case once_async_claim:
   if(claim!=once_async_claim){last8(87);return 0;}
   *pending=1;
   return 1;
  default:last8(31);return 0;
  }
 }
}

static int MS f_InitOnceComplete(uint64_t *once,unsigned flags,void *context)
{
 uint64_t value=(uintptr_t)context;
 if(!once||(flags&~(once_async|once_failed))||(value&once_tag_mask)||
    ((flags&once_failed)&&(context||(flags&once_async)))){
  last8(87);
  return 0;
 }
 uint64_t state=flags&once_async?once_async_claim:once_sync_claim;
 if(!__atomic_compare_exchange_n(once,&state,flags&once_failed?0:value|once_published,0,
                                  __ATOMIC_RELEASE,__ATOMIC_ACQUIRE)){
  last8(state==once_sync_claim||state==once_async_claim?87:31);
  return 0;
 }
 if(!(flags&once_async))sys8(W8_SYS_WAKE,(uintptr_t)once,UINT32_MAX,0,0,0);
 return 1;
}

typedef int (MS *once_callback148)(uint64_t *,void *,void **);

int MS f_InitOnceExecuteOnce(uint64_t *once,once_callback148 callback,void *argument,void **out)
{
 if(!callback){last8(87);return 0;}
 int pending;
 if(!f_InitOnceBeginInitialize(once,0,&pending,out))return 0;
 if(!pending)return 1;
 void *context=0;
 if(!callback(once,argument,&context)){
  f_InitOnceComplete(once,once_failed,0);
  return 0;
 }
 if(!f_InitOnceComplete(once,0,context)){
  f_InitOnceComplete(once,once_failed,0);
  return 0;
 }
 if(out)*out=context;
 return 1;
}

/* The native interface passes the caller's context pointer straight through,
 * including NULL. Return NTSTATUS and preserve callback changes to LastError. */
static int32_t MS rtl_run_once36(uint64_t *once,once_callback148 callback,
                                  void *argument,void **out){
 const int32_t invalid=(int32_t)0xc000000du,failed=(int32_t)0xc0000001u;
 if(!once||!callback||((uintptr_t)once&7))return invalid;
 unsigned saved=f_GetLastError();
 int pending;
 if(!f_InitOnceBeginInitialize(once,0,&pending,out)){
  unsigned error=f_GetLastError();last8(saved);
  return error==87?invalid:failed;
 }
 if(!pending)return 0;
 int ok=callback(once,argument,out);
 saved=f_GetLastError();
 if(!ok){
  f_InitOnceComplete(once,once_failed,0);
  last8(saved);
  return failed;
 }
 if(!f_InitOnceComplete(once,0,out?*out:0)){
  f_InitOnceComplete(once,once_failed,0);
  last8(saved);
  return invalid;
 }
 return 0;
}
