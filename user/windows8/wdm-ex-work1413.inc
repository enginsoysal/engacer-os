typedef void (MS *executive_work_routine1413)(void *);
typedef struct {
 uintptr_t next,previous;
 executive_work_routine1413 routine;
 void *context;
} executive_work_item1413;
typedef struct {executive_work_item1413 *item;unsigned queue;} executive_work_entry1413;
static struct {
 HANDLE event,thread;
 uint64_t spin;
 unsigned requested,stopping,count;
 executive_work_entry1413 entries[16];
} executive_work1413;

static void executive_work_wake1413(void){
 if(sys8(W8_SYS_SYNC_OPERATION,executive_work1413.event,1,0,0,0))
  fail8("Private executive worker signal failed.");
}

static unsigned MS executive_work_run1413(void *unused){
 (void)unused;
 for(;;){
  uint8_t level=driver_spin_acquire1413(&executive_work1413.spin);
  if(executive_work1413.count){
   executive_work_item1413 *item=executive_work1413.entries[0].item;
   executive_work_routine1413 routine=item->routine;
   void *context=item->context;
   item->next=item->previous=0;
   unsigned count=--executive_work1413.count;
   for(unsigned i=0;i<count;++i)executive_work1413.entries[i]=executive_work1413.entries[i+1];
   driver_spin_release1413(&executive_work1413.spin,level);
   if(!feature_module1413||!driver_callback1413(feature_module1413,(uintptr_t)routine))
    fail8("Invalid private executive worker callback.");
   routine(context);
   continue;
  }
  unsigned stopping=executive_work1413.stopping;
  driver_spin_release1413(&executive_work1413.spin,level);
  if(stopping)return 0;
  w8_wait_request142 wait={.handles={executive_work1413.event},.count=1,.timeout=UINT32_MAX};
  if(sys8(W8_SYS_WAIT_OBJECTS,(uintptr_t)&wait,0,0,0,0))
   fail8("Private executive worker wait failed.");
 }
}

static int32_t executive_work_start1413(void){
 if(!executive_work1413.requested)return 0;
 w8_sync_request142 request={.kind=1,.maximum=1};
 w8_sync_result142 result={0};
 const int32_t resources=(int32_t)0xc000009au;
 if(sys8(W8_SYS_SYNC_CREATE,(uintptr_t)&request,(uintptr_t)&result,0,0,0))return resources;
 executive_work1413.event=result.handle;
 driver_spin_initialize1413(&executive_work1413.spin);
 executive_work1413.thread=driver_worker_start1413(executive_work_run1413,0);
 return executive_work1413.thread?0:resources;
}

static void executive_work_stop1413(void){
 if(executive_work1413.thread){
  uint8_t level=driver_spin_acquire1413(&executive_work1413.spin);
  executive_work1413.stopping=1;
  executive_work_wake1413();
  driver_spin_release1413(&executive_work1413.spin,level);
  driver_worker_join1413(executive_work1413.thread);
  executive_work1413.thread=0;
 }
 if(executive_work1413.event){
  if(sys8(W8_SYS_SYNC_CLOSE,executive_work1413.event,0,0,0,0))
   fail8("Private executive worker event close failed.");
  executive_work1413.event=0;
 }
}

static void MS executive_work_queue1413(executive_work_item1413 *item,unsigned queue){
 if(!executive_work1413.thread||!item||((uintptr_t)item&7)||queue>1)
  fail8("Invalid private executive work item.");
 uint8_t level=driver_spin_acquire1413(&executive_work1413.spin);
 unsigned count=executive_work1413.count;
 if(executive_work1413.stopping||item->next||count==16){
  driver_spin_release1413(&executive_work1413.spin,level);
  fail8("Private executive work item is already queued or its queue is unavailable.");
 }
 unsigned index=count;
 while(index&&executive_work1413.entries[index-1].queue>queue){
  executive_work1413.entries[index]=executive_work1413.entries[index-1];
  --index;
 }
 item->next=(uintptr_t)item;
 executive_work1413.entries[index]=(executive_work_entry1413){item,queue};
 executive_work1413.count=count+1;
 executive_work_wake1413();
 driver_spin_release1413(&executive_work1413.spin,level);
}
