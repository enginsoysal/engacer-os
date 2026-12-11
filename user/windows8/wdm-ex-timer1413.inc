/* One-shot executive timers use the native dispatcher timer and a private
 * callback worker. Unlimited no-wake timers do not arm an idle wakeup. */
typedef void (MS *executive_timer_callback1413)(void *,void *);
typedef struct {
 HANDLE alarm,stop,worker;
 executive_timer_callback1413 callback;
 void *context;
 uint64_t spin;
 unsigned deferred,closing;
} executive_timer1413;

static lock142 executive_timer_lock1413;
static executive_timer1413 executive_timers1413[8];

static unsigned MS executive_timer_run1413(void *context){
 executive_timer1413 *timer=context;
 w8_wait_request142 wait={.handles={timer->stop,timer->alarm},.count=2,.timeout=UINT32_MAX};
 for(;;){
  int64_t result=(int64_t)sys8(W8_SYS_WAIT_OBJECTS,(uintptr_t)&wait,0,0,0,0);
  if(!result)return 0;
  if(result!=1)fail8("Private executive timer wait failed.");
  uint8_t level=driver_spin_acquire1413(&timer->spin);
  timer->callback(timer,timer->context);
  driver_spin_release1413(&timer->spin,level);
 }
}

static HANDLE executive_timer_object1413(unsigned kind){
 w8_sync_request142 create={.kind=kind,.maximum=1};
 w8_sync_result142 event={0};
 if(sys8(W8_SYS_SYNC_CREATE,(uintptr_t)&create,(uintptr_t)&event,0,0,0))return 0;
 return event.handle;
}

static void executive_timer_close1413(executive_timer1413 *timer){
 if(timer->worker)driver_worker_join1413(timer->worker);
 if(timer->alarm&&sys8(W8_SYS_SYNC_CLOSE,timer->alarm,0,0,0,0))
  fail8("Private executive timer could not close.");
 if(timer->stop&&sys8(W8_SYS_SYNC_CLOSE,timer->stop,0,0,0,0))
  fail8("Private executive timer stop event could not close.");
 memset(timer,0,sizeof(*timer));
}

static executive_timer1413 *executive_timer_find1413(const void *object){
 for(unsigned i=0;i<8;i++)if(object==&executive_timers1413[i]&&executive_timers1413[i].alarm)
  return &executive_timers1413[i];
 return 0;
}

static void *MS executive_timer_allocate1413(executive_timer_callback1413 callback,void *context,unsigned flags){
 if(driver_execution_level1413()||(flags&~8u)||
    !driver_callback1413(feature_module1413,(uintptr_t)callback))return 0;
 lock_enter142(&executive_timer_lock1413);
 executive_timer1413 *timer=0;
 for(unsigned i=0;i<8;i++)if(!executive_timers1413[i].alarm){
  timer=&executive_timers1413[i];break;
 }
 if(timer){
  timer->alarm=executive_timer_object1413(3);
  timer->stop=executive_timer_object1413(1);
  timer->deferred=!!(flags&8u);
  timer->callback=callback;
  timer->context=context;
  driver_spin_initialize1413(&timer->spin);
  if(timer->alarm&&timer->stop)timer->worker=driver_worker_start1413(executive_timer_run1413,timer);
  if(!timer->worker){executive_timer_close1413(timer);timer=0;}
 }
 lock_leave142(&executive_timer_lock1413);
 return timer;
}

static uint8_t MS executive_timer_set1413(void *object,int64_t due,int64_t period,const int64_t *parameters){
 if(driver_execution_level1413()||due>=0||period||
    (parameters&&(!interface_access1413(parameters,16,1)||parameters[0]||parameters[1]!=-1)))
  fail8("Unsupported private executive timer parameters.");
 lock_enter142(&executive_timer_lock1413);
 executive_timer1413 *timer=executive_timer_find1413(object);
 if(!timer||timer->closing||timer->deferred!=!!parameters)fail8("Invalid private executive timer.");
 uint64_t units=(uint64_t)(-(due+1))+1,delay=units/10000+(units%10000!=0);
 uint64_t now=sys8(W8_SYS_TIME,0,0,0,0,0);
 unsigned operation=timer->deferred?W8_SYNC_TIMER_REPLACE_DEFERRED1413:W8_SYNC_TIMER_REPLACE1413;
 int64_t previous=(int64_t)sys8(W8_SYS_SYNC_OPERATION,timer->alarm,operation,now+delay,0,0);
 lock_leave142(&executive_timer_lock1413);
 if(previous<0)fail8("Private executive timer could not be armed.");
 return (uint8_t)previous;
}

static uint8_t MS executive_timer_delete1413(void *object,uint8_t cancel,uint8_t wait,const void *parameters){
 if(driver_execution_level1413()||cancel>1||wait>1||parameters)
  fail8("Unsupported private executive timer deletion.");
 lock_enter142(&executive_timer_lock1413);
 executive_timer1413 *timer=executive_timer_find1413(object);
 if(!timer||timer->closing)fail8("Invalid private executive timer deletion.");
 timer->closing=1;
 int64_t previous=(int64_t)sys8(W8_SYS_SYNC_OPERATION,timer->alarm,W8_SYNC_TIMER_CANCEL1413,0,0,0);
 if(previous<0||sys8(W8_SYS_SYNC_OPERATION,timer->stop,1,0,0,0))
  fail8("Private executive timer could not stop.");
 lock_leave142(&executive_timer_lock1413);
 if(wait){
  executive_timer_close1413(timer);
 }
 return cancel?(uint8_t)previous:0;
}

static void executive_timer_stop_all1413(void){
 for(unsigned i=0;i<8;i++){
  executive_timer1413 *timer=&executive_timers1413[i];
  if(!timer->alarm)continue;
  if(timer->closing)executive_timer_close1413(timer);
  else executive_timer_delete1413(timer,1,1,0);
 }
}
