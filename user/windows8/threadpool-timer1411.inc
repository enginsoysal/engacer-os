typedef struct {
 HANDLE event;
 unsigned users;
} pool_timer_completion1411;

typedef struct pool_timer1411 {
 struct pool_timer1411 *next;
 uint64_t handle,deadline,callback,context;
 HANDLE changed;
 unsigned armed,period,closed,running;
 pool_timer_completion1411 *completion;
} pool_timer1411;

static pool_timer1411 *pool_timers1411;
static uint64_t pool_timer_generation1411;
static lock142 pool_timer_lock1411;

/* The callback and each waiter own a reference to this dispatch's event. */
static void release_pool_timer_completion1411(pool_timer_completion1411 *completion){
 if(!--completion->users){
  f_CloseHandle(completion->event);
  free8(completion);
 }
}

static pool_timer1411 **find_pool_timer1411(uint64_t handle){
 pool_timer1411 **slot=&pool_timers1411;
 while(*slot&&(*slot)->handle!=handle)slot=&(*slot)->next;
 return slot;
}

static unsigned MS pool_timer_worker1411(void *opaque){
 pool_timer1411 *timer=opaque;
 for(;;){
  lock_enter142(&pool_timer_lock1411);
  if(timer->closed){lock_leave142(&pool_timer_lock1411);break;}
  uint64_t now=sys8(W8_SYS_TIME,0,0,0,0,0);
  if(timer->armed&&now>=timer->deadline){
   if(timer->period){
    uint64_t periods=(now-timer->deadline)/timer->period+1;
    if(periods>(UINT64_MAX-timer->deadline)/timer->period)timer->armed=0;
    else timer->deadline+=periods*timer->period;
   }else timer->armed=0;
   timer->running=1;
   lock_leave142(&pool_timer_lock1411);
   ((void(MS*)(void*,void*,uint64_t))(uintptr_t)timer->callback)(
     timer,(void*)(uintptr_t)timer->context,timer->handle);
   lock_enter142(&pool_timer_lock1411);
   timer->running=0;
   pool_timer_completion1411 *completion=timer->completion;
   timer->completion=0;
   if(completion){
    f_SetEvent(completion->event);
    release_pool_timer_completion1411(completion);
   }
   lock_leave142(&pool_timer_lock1411);
   continue;
  }
  uint64_t delay=timer->armed?timer->deadline-now:UINT64_MAX;
  unsigned timeout=timer->armed?(delay>=UINT32_MAX?UINT32_MAX-1:(unsigned)delay):UINT32_MAX;
  lock_leave142(&pool_timer_lock1411);
  f_WaitForSingleObject(timer->changed,timeout);
 }
 f_CloseHandle(timer->changed);
 free8(timer);
 return 0;
}

static uint64_t MS f_CreateThreadpoolTimer(uint64_t callback,void *context,const void *environment){
 if(environment||!callback||sys8(W8_SYS_ACCESS,callback,1,5,0,0)){
  last8(environment?50:87);return 0;
 }
 pool_timer1411 *timer=calloc8(1,sizeof(*timer));
 if(!timer){last8(8);return 0;}
 timer->changed=f_CreateEventW(0,0,0,0);
 if(!timer->changed){free8(timer);return 0;}
 timer->callback=callback;
 timer->context=(uintptr_t)context;
 lock_enter142(&pool_timer_lock1411);
 HANDLE worker=0;
 if(pool_timer_generation1411!=UINT32_MAX){
  timer->handle=UINT64_C(0x5450000000000000)|++pool_timer_generation1411;
  worker=f_CreateThread(0,0,(uintptr_t)pool_timer_worker1411,timer,0,0);
 }
 if(!worker){
  lock_leave142(&pool_timer_lock1411);f_CloseHandle(timer->changed);free8(timer);last8(8);return 0;
 }
 timer->next=pool_timers1411;
 pool_timers1411=timer;
 uint64_t handle=timer->handle;
 lock_leave142(&pool_timer_lock1411);
 f_CloseHandle(worker);
 return handle;
}

static void MS f_SetThreadpoolTimer(uint64_t handle,const int64_t *due,unsigned period,unsigned window){
 (void)window;
 if(due&&sys8(W8_SYS_ACCESS,(uintptr_t)due,sizeof(*due),1,0,0)){last8(998);return;}
 uint64_t deadline=0;
 if(due){
  int64_t value=*due;
  uint64_t clock=value<0?0:sys8(W8_SYS_TIME,1,0,0,0,0);
  uint64_t units=value<0?(uint64_t)(-(value+1))+1:(uint64_t)value>clock?(uint64_t)value-clock:0;
  uint64_t now=sys8(W8_SYS_TIME,0,0,0,0,0),delay=units/10000+(units%10000!=0);
  deadline=delay>UINT64_MAX-now?UINT64_MAX:now+delay;
 }
 lock_enter142(&pool_timer_lock1411);
 pool_timer1411 *timer=*find_pool_timer1411(handle);
 if(timer){
  timer->deadline=deadline;timer->period=period;timer->armed=due!=0;
  f_SetEvent(timer->changed);
 }else last8(6);
 lock_leave142(&pool_timer_lock1411);
}

static void MS f_CloseThreadpoolTimer(uint64_t handle){
 lock_enter142(&pool_timer_lock1411);
 pool_timer1411 **slot=find_pool_timer1411(handle),*timer=*slot;
 if(timer){*slot=timer->next;timer->closed=1;f_SetEvent(timer->changed);}
 else last8(6);
 lock_leave142(&pool_timer_lock1411);
}

static void MS f_WaitForThreadpoolTimerCallbacks(uint64_t handle,int cancel_pending){
 /* This timer dispatches directly on its worker. Armed expirations are not queued callbacks. */
 (void)cancel_pending;
 lock_enter142(&pool_timer_lock1411);
 pool_timer1411 *timer=*find_pool_timer1411(handle);
 if(!timer||!timer->running){
  if(!timer)last8(6);
  lock_leave142(&pool_timer_lock1411);
  return;
 }
 pool_timer_completion1411 *completion=timer->completion;
 if(!completion){
  completion=calloc8(1,sizeof(*completion));
  if(completion)completion->event=f_CreateEventW(0,1,0,0);
  if(!completion||!completion->event){
   free8(completion);
   lock_leave142(&pool_timer_lock1411);
   fail8("Could not allocate a timer callback completion event.");
  }
  completion->users=1;
  timer->completion=completion;
 }
 ++completion->users;
 lock_leave142(&pool_timer_lock1411);
 unsigned status=f_WaitForSingleObject(completion->event,UINT32_MAX);
 lock_enter142(&pool_timer_lock1411);
 release_pool_timer_completion1411(completion);
 lock_leave142(&pool_timer_lock1411);
 if(status)fail8("Could not wait for the timer callback to complete.");
}
