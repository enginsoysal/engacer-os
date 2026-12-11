/* Private v1 PoFx with an F0 component and driver-managed USB device power. */
typedef void (MS *pofx_callback1413)(void *);
typedef struct {
 uint32_t version,components;
 uintptr_t component_active,component_idle,component_transition;
 pofx_callback1413 required,not_required;
 uintptr_t control;
 void *context;
 uint8_t component_id[16];
 uint32_t idle_count,deepest_wake;
 uintptr_t idle_states;
} pofx_descriptor1413;
_Static_assert(offsetof(pofx_descriptor1413,component_id)==64,"PoFx V1 component offset");
_Static_assert(sizeof(pofx_descriptor1413)==96,"PoFx V1 one component descriptor");

enum {POFX_ON1413,POFX_GOING_IDLE1413,POFX_IDLE1413,POFX_RESUMING1413};
static lock142 pofx_lock1413;
static uint64_t pofx_generation1413;
static struct {
 uint64_t handle,timeout,deadline;
 HANDLE event,worker;
 pofx_callback1413 required,not_required;
 void *context;
 unsigned refs,started,stopping,phase;
} pofx1413;

static void pofx_signal1413(void){
 if(sys8(W8_SYS_SYNC_OPERATION,pofx1413.event,1,0,0,0))
  fail8("Private PoFx worker could not be signaled.");
}

static unsigned MS pofx_run1413(void *unused){
 (void)unused;
 for(;;){
  pofx_callback1413 callback=0;
  uint32_t delay=UINT32_MAX;
  lock_enter142(&pofx_lock1413);
  if(pofx1413.stopping){lock_leave142(&pofx_lock1413);return 0;}
  if(pofx1413.started){
   if(pofx1413.phase==POFX_ON1413&&!pofx1413.refs){
    uint64_t now=sys8(W8_SYS_TIME,0,0,0,0,0);
    if(now>=pofx1413.deadline){
     pofx1413.phase=POFX_GOING_IDLE1413;
     callback=pofx1413.not_required;
    }else{
     uint64_t remaining=pofx1413.deadline-now;
     delay=remaining>=UINT32_MAX?UINT32_MAX-1:(uint32_t)remaining;
    }
   }else if(pofx1413.phase==POFX_IDLE1413&&pofx1413.refs){
    pofx1413.phase=POFX_RESUMING1413;
    callback=pofx1413.required;
   }
  }
  void *context=pofx1413.context;
  w8_wait_request142 wait={.handles={pofx1413.event},.count=1,.timeout=delay};
  lock_leave142(&pofx_lock1413);
  if(callback)callback(context);
  else{
   int64_t result=(int64_t)sys8(W8_SYS_WAIT_OBJECTS,(uintptr_t)&wait,0,0,0,0);
   if(result!=0&&result!=258)fail8("Private PoFx worker wait failed.");
  }
 }
}

static int32_t MS pofx_register1413(wdm1413_device_object *device,
 const pofx_descriptor1413 *description,uint64_t *result){
 const int32_t invalid=(int32_t)0xc000000du,unsupported=(int32_t)0xc00000bbu;
 if(driver_execution_level1413()||!interface_access1413(result,sizeof(*result),2)||
    !interface_access1413(description,2*sizeof(uint32_t),1))return invalid;
 *result=0;
 if(description->version!=1||description->components!=1)return unsupported;
 if(!interface_access1413(description,sizeof(*description),1))return invalid;
 if(description->idle_count!=1||description->component_active||description->component_idle||
    description->component_transition||description->control)return unsupported;
 if(!interface_access1413((void *)description->idle_states,24,1)||
    !driver_callback1413(feature_module1413,(uintptr_t)description->required)||
    !driver_callback1413(feature_module1413,(uintptr_t)description->not_required))return invalid;
 if(!device||device!=driver_usb_pdo1413||!driver_usb_session1413||
    driver_device_closing1413)return unsupported;
 lock_enter142(&pofx_lock1413);
 if(pofx1413.handle||pofx_generation1413==UINT64_MAX){
  lock_leave142(&pofx_lock1413);
  return (int32_t)0xc000009au;
 }
 w8_sync_request142 create={.kind=1,.maximum=1};
 w8_sync_result142 event={0};
 if(sys8(W8_SYS_SYNC_CREATE,(uintptr_t)&create,(uintptr_t)&event,0,0,0)){
  lock_leave142(&pofx_lock1413);
  return (int32_t)0xc000009au;
 }
 pofx1413.event=event.handle;
 pofx1413.worker=driver_worker_start1413(pofx_run1413,0);
 if(!pofx1413.worker){
  sys8(W8_SYS_SYNC_CLOSE,event.handle,0,0,0,0);
  pofx1413.event=0;
  lock_leave142(&pofx_lock1413);
  return (int32_t)0xc000009au;
 }
 pofx1413.handle=++pofx_generation1413;
 pofx1413.required=description->required;
 pofx1413.not_required=description->not_required;
 pofx1413.context=description->context;
 *result=pofx1413.handle;
 lock_leave142(&pofx_lock1413);
 return 0;
}

static void pofx_rearm1413(void){
 uint64_t now=sys8(W8_SYS_TIME,0,0,0,0,0);
 pofx1413.deadline=pofx1413.timeout>UINT64_MAX-now?UINT64_MAX:now+pofx1413.timeout;
}

static void pofx_check1413(uint64_t handle){
 if(!handle||handle!=pofx1413.handle||pofx1413.stopping)
  fail8("Invalid private PoFx registration.");
}

static void MS pofx_start1413(uint64_t handle){
 lock_enter142(&pofx_lock1413);
 pofx_check1413(handle);
 if(pofx1413.started)fail8("Private PoFx registration was already started.");
 pofx1413.started=1;
 pofx_rearm1413();
 pofx_signal1413();
 lock_leave142(&pofx_lock1413);
}

static void MS pofx_timeout1413(uint64_t handle,uint64_t timeout){
 lock_enter142(&pofx_lock1413);
 pofx_check1413(handle);
 pofx1413.timeout=timeout/10000+(timeout%10000!=0);
 lock_leave142(&pofx_lock1413);
}

static void pofx_reference1413(uint64_t handle,unsigned component,unsigned flags,unsigned add){
 if(component||(flags&~2u)||driver_execution_level1413())
  fail8("Unsupported private PoFx component operation.");
 lock_enter142(&pofx_lock1413);
 pofx_check1413(handle);
 if(add){
  if(pofx1413.refs==UINT32_MAX)fail8("Private PoFx reference overflow.");
  ++pofx1413.refs;
 }else{
  if(!pofx1413.refs)fail8("Unbalanced private PoFx idle reference.");
  if(!--pofx1413.refs)pofx_rearm1413();
 }
 pofx_signal1413();
 lock_leave142(&pofx_lock1413);
}

static void MS pofx_activate1413(uint64_t handle,unsigned component,unsigned flags){
 pofx_reference1413(handle,component,flags,1);
}

static void MS pofx_idle1413(uint64_t handle,unsigned component,unsigned flags){
 pofx_reference1413(handle,component,flags,0);
}

static void pofx_ack1413(uint64_t handle,unsigned phase,unsigned next){
 lock_enter142(&pofx_lock1413);
 if(!handle||handle!=pofx1413.handle)fail8("Invalid private PoFx acknowledgment.");
 if(!pofx1413.stopping&&pofx1413.phase==phase){
  pofx1413.phase=next;
  if(next==POFX_ON1413&&!pofx1413.refs)pofx_rearm1413();
  pofx_signal1413();
 }
 lock_leave142(&pofx_lock1413);
}

static void MS pofx_powered1413(uint64_t handle){
 pofx_ack1413(handle,POFX_RESUMING1413,POFX_ON1413);
}

static void MS pofx_not_required1413(uint64_t handle){
 pofx_ack1413(handle,POFX_GOING_IDLE1413,POFX_IDLE1413);
}

static void pofx_stop1413(void){
 lock_enter142(&pofx_lock1413);
 HANDLE worker=pofx1413.worker;
 if(worker){pofx1413.stopping=1;pofx_signal1413();}
 lock_leave142(&pofx_lock1413);
 if(worker){
  driver_worker_join1413(worker);
  if(sys8(W8_SYS_SYNC_CLOSE,pofx1413.event,0,0,0,0))
   fail8("Private PoFx event could not be closed.");
  lock_enter142(&pofx_lock1413);
  pofx1413.worker=pofx1413.event=0;
  lock_leave142(&pofx_lock1413);
 }
}

static void MS pofx_unregister1413(uint64_t handle){
 if(driver_execution_level1413())fail8("Invalid private PoFx unregister level.");
 lock_enter142(&pofx_lock1413);
 if(!handle||handle!=pofx1413.handle)fail8("Invalid private PoFx unregister handle.");
 lock_leave142(&pofx_lock1413);
 pofx_stop1413();
 lock_enter142(&pofx_lock1413);
 memset(&pofx1413,0,sizeof(pofx1413));
 lock_leave142(&pofx_lock1413);
}
