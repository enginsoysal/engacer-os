/* One native worker per wait, like the timer implementation. The first
 * event interrupts a pending wait when a new registration is published.
 * Generation checks prevent callbacks for superseded registrations. */
typedef struct pool_wait36 {
 struct pool_wait36 *next;
 HANDLE id,changed,object;
 uint64_t deadline,revision,callback;
 void *context;
 unsigned closed,running,registered,once,interval,callback_tid;
 HANDLE signal;
 pool_timer_completion1411 *completion;
} pool_wait36;
static pool_wait36 *pool_waits36;
static unsigned pool_sequence36;
static pool_wait36 **pool_slot36(HANDLE id){
 pool_wait36 **p=&pool_waits36;
 while(*p&&(*p)->id!=id)p=&(*p)->next;
 return p;
}
static unsigned MS pool_worker36(void *arg){
 pool_wait36 *w=arg;
 for(;;){
  lock_enter142(&pool_timer_lock1411);
  if(w->closed){lock_leave142(&pool_timer_lock1411);break;}
  HANDLE handles[]={w->changed,w->object};
  uint64_t revision=w->revision;
  unsigned timeout=UINT32_MAX;
  if(w->object&&w->deadline!=UINT64_MAX){
   uint64_t now=sys8(W8_SYS_TIME,0,0,0,0,0);
   uint64_t delta=w->deadline>now?w->deadline-now:0;
   timeout=delta>=UINT32_MAX?UINT32_MAX-1:(unsigned)delta;
  }
  lock_leave142(&pool_timer_lock1411);
  unsigned status=f_WaitForMultipleObjects(handles[1]?2:1,handles,0,timeout);
  if(!status)continue;
  lock_enter142(&pool_timer_lock1411);
  if(w->closed||w->revision!=revision||
     (status==258&&sys8(W8_SYS_TIME,0,0,0,0,0)<w->deadline)){
   lock_leave142(&pool_timer_lock1411);continue;
  }
  w->object=0;
  if(status!=1&&status!=129&&status!=258){
   lock_leave142(&pool_timer_lock1411);continue;
  }
  w->running=1;w->callback_tid=tid142();
  lock_leave142(&pool_timer_lock1411);
  if(w->registered)
   ((void(MS*)(void*,unsigned char))(uintptr_t)w->callback)(w->context,status==258);
  else ((void(MS*)(void*,void*,HANDLE,unsigned))(uintptr_t)w->callback)(
   w,w->context,w->id,status==258?258:status-1);
  lock_enter142(&pool_timer_lock1411);
  w->running=0;w->callback_tid=0;
  if(w->registered&&!w->once&&!w->closed){
   w->object=handles[1];
   w->deadline=w->interval==UINT32_MAX?UINT64_MAX:sys8(W8_SYS_TIME,0,0,0,0,0)+w->interval;
  }
  pool_timer_completion1411 *done=w->completion;
  w->completion=0;
  if(done){f_SetEvent(done->event);release_pool_timer_completion1411(done);}
  lock_leave142(&pool_timer_lock1411);
 }
 HANDLE signal=w->signal;
 f_CloseHandle(w->changed);free8(w);
 if(signal)f_SetEvent(signal);
 return 0;
}
static HANDLE create_pool_wait36(uint64_t cb,void *context,const void *env,HANDLE *out,
                                 HANDLE object,unsigned interval,unsigned once){
 if(env||!cb||sys8(W8_SYS_ACCESS,cb,1,5,0,0)){last8(env?50:87);return 0;}
 pool_wait36 *w=calloc8(1,sizeof(*w));
 if(!w){last8(8);return 0;}
 w->changed=f_CreateEventW(0,0,0,0);
 if(!w->changed){free8(w);return 0;}
 w->callback=cb;w->context=context;
 if(out){
  w->registered=1;w->interval=interval;w->once=once;w->object=object;
  w->deadline=interval==UINT32_MAX?UINT64_MAX:sys8(W8_SYS_TIME,0,0,0,0,0)+interval;
 }
 lock_enter142(&pool_timer_lock1411);
 HANDLE thread=0;
 if(pool_sequence36!=UINT32_MAX){
  w->id=UINT64_C(0x5754000000000000)|++pool_sequence36;
  thread=f_CreateThread(0,0,(uintptr_t)pool_worker36,w,0,0);
 }
 if(!thread){
  lock_leave142(&pool_timer_lock1411);
  f_CloseHandle(w->changed);free8(w);last8(8);return 0;
 }
 w->next=pool_waits36;pool_waits36=w;HANDLE id=w->id;
 if(out)*out=id;
 lock_leave142(&pool_timer_lock1411);
 f_CloseHandle(thread);return id;
}
static void MS f_SetThreadpoolWait(HANDLE id,HANDLE object,const int64_t *due){
 uint64_t deadline=UINT64_MAX;
 if(object&&due){
  if(sys8(W8_SYS_ACCESS,(uintptr_t)due,8,1,0,0)){last8(998);return;}
  int64_t value=*due;
  uint64_t clock=value<0?0:sys8(W8_SYS_TIME,1,0,0,0,0);
  uint64_t units=value<0?(uint64_t)(-(value+1))+1:(uint64_t)value>clock?(uint64_t)value-clock:0;
  deadline=sys8(W8_SYS_TIME,0,0,0,0,0)+units/10000+(units%10000!=0);
 }
 lock_enter142(&pool_timer_lock1411);
 pool_wait36 *w=*pool_slot36(id);
 if(w&&!w->registered){w->object=object;w->deadline=deadline;++w->revision;f_SetEvent(w->changed);}
 else last8(6);
 lock_leave142(&pool_timer_lock1411);
}
static void MS f_CloseThreadpoolWait(HANDLE id){
 lock_enter142(&pool_timer_lock1411);
 pool_wait36 **slot=pool_slot36(id),*w=*slot;
 if(w&&!w->registered){*slot=w->next;w->closed=1;f_SetEvent(w->changed);}
 else last8(6);
 lock_leave142(&pool_timer_lock1411);
}
/* Dispatch is inline on the waiter, so there is no separate pending
 * callback queue to cancel. Already running callbacks always drain. */
static void MS f_WaitForThreadpoolWaitCallbacks(HANDLE id,int cancel_pending){
 (void)cancel_pending;
 lock_enter142(&pool_timer_lock1411);
 pool_wait36 *w=*pool_slot36(id);
 if(!w||w->registered||!w->running){
  if(!w||w->registered)last8(6);
  lock_leave142(&pool_timer_lock1411);return;
 }
 pool_timer_completion1411 *done=w->completion;
 if(!done){
  done=calloc8(1,sizeof(*done));
  if(done)done->event=f_CreateEventW(0,1,0,0);
  if(!done||!done->event){
   free8(done);lock_leave142(&pool_timer_lock1411);
   fail8("Unable to allocate a wait completion event.");
  }
  done->users=1;w->completion=done;
 }
 ++done->users;
 lock_leave142(&pool_timer_lock1411);
 unsigned result=f_WaitForSingleObject(done->event,UINT32_MAX);
 lock_enter142(&pool_timer_lock1411);
 release_pool_timer_completion1411(done);
 lock_leave142(&pool_timer_lock1411);
 if(result)fail8("Wait callback completion failed.");
}
typedef struct {void (MS *callback)(void*,void*);void *context;} simple_job36;
static unsigned MS simple_worker36(void *arg){
 simple_job36 *job=arg;
 job->callback(job,job->context);free8(job);return 0;
}
static int MS f_TrySubmitThreadpoolCallback(uint64_t cb,void *context,const void *env){
 if(env||!cb||sys8(W8_SYS_ACCESS,cb,1,5,0,0)){last8(env?50:87);return 0;}
 simple_job36 *job=alloc8(sizeof(*job));
 if(!job){last8(8);return 0;}
 job->callback=(void(MS*)(void*,void*))(uintptr_t)cb;job->context=context;
 HANDLE thread=f_CreateThread(0,0,(uintptr_t)simple_worker36,job,0,0);
 if(!thread){free8(job);return 0;}
 f_CloseHandle(thread);return 1;
}
static HANDLE MS f_CreateThreadpoolWait(uint64_t cb,void *context,const void *env){
 return create_pool_wait36(cb,context,env,0,0,0,0);
}
static int MS f_RegisterWaitForSingleObject(HANDLE *out,HANDLE object,uint64_t cb,
                                            void *context,unsigned interval,unsigned flags){
 if(flags&~8u){last8(50);return 0;}
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0)){last8(998);return 0;}
 w8_wait_request142 check={0};
 check.count=1;check.all=32;check.handles[0]=object;
 int64_t status=(int64_t)sys8(W8_SYS_WAIT_OBJECTS,(uintptr_t)&check,0,0,0,0);
 if(status<0){last8((unsigned)-status);return 0;}
 return create_pool_wait36(cb,context,0,out,object,interval,flags&8)!=0;
}
static int MS f_UnregisterWaitEx(HANDLE id,HANDLE completion){
 int sync=completion==UINT64_MAX;
 HANDLE signal=sync?f_CreateEventW(0,0,0,0):completion;
 if(sync&&!signal)return 0;
 lock_enter142(&pool_timer_lock1411);
 pool_wait36 **slot=pool_slot36(id),*w=*slot;
 unsigned error=!w||!w->registered?6:sync&&w->callback_tid==tid142()?1131:0;
 if(error){
  lock_leave142(&pool_timer_lock1411);
  if(sync)f_CloseHandle(signal);
  last8(error);return 0;
 }
 int pending=w->running;
 *slot=w->next;w->signal=signal;w->closed=1;
 f_SetEvent(w->changed);
 lock_leave142(&pool_timer_lock1411);
 if(sync){
  unsigned result=f_WaitForSingleObject(signal,UINT32_MAX);
  unsigned saved=f_GetLastError();f_CloseHandle(signal);
  if(result){last8(saved);return 0;}
 }else if(pending){last8(997);return 0;}
 return 1;
}
static int MS f_UnregisterWait(HANDLE id){return f_UnregisterWaitEx(id,0);}
static int MS f_SetWaitableTimerEx(HANDLE timer,const int64_t *due,int period,
                                  void *callback,void *arg,void *resume,unsigned tolerance){
 /* A zero scheduling delay lies within every requested tolerance. */
 (void)tolerance;
 if(resume||callback){last8(50);return 0;}
 if(!due){last8(87);return 0;}
 if(sys8(W8_SYS_ACCESS,(uintptr_t)due,8,1,0,0)){last8(998);return 0;}
 return f_SetWaitableTimer(timer,due,period,callback,arg,0);
}
