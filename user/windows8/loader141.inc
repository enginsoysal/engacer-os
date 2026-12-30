/* Checked streaming AMD64 loader. Inspection never calls foreign entry points. */
#include <engine/winimage1411.h>
#include "module142.h"
#ifdef ENGINE_M14
#include <engine/windows/wdm1413.h>
#include <engine/windows/guid.h>
#include <engine/windows/usb_interface1413.h>
#include <engine/usb_descriptor.h>
static unsigned driver_image1413,driver_active1413,driver_completed1413;
static uint32_t driver_export_mapped1413;
static unsigned driver_export_count1413;
static wdm1413_irp *driver_request1413;
static lock142 driver_request_lock1413;
static lock142 driver_cancel_lock1413,driver_cancel_call_lock1413;
static unsigned driver_pending_owner1413,driver_requestor_pid1413;
static uint64_t driver_wdf_cancel_owner1413;
#define WDF_CANCEL_SIGNALED1413 (UINT64_C(1)<<63)
static wdm1413_irp *driver_wmi_request1413;
static unsigned driver_wmi_completions1413;
static lock142 driver_device_lock1413;
static wdm1413_device_object *driver_device1413,*driver_usb_pdo1413;
static wdm1413_device_object *driver_children1413[8];
static unsigned driver_child_refs1413[8];
static uint32_t driver_child_power1413[8];
static uint32_t driver_device_power1413,driver_usb_pdo_power1413;
static wdm1413_device_object *driver_child_lower1413[8];
static unsigned driver_device_refs1413,driver_usb_pdo_refs1413,driver_device_closing1413;
static uint64_t driver_usb_session1413;
static wdm1413_driver_object *driver_log_owner1413;
static unsigned driver_callback1413(const module141 *module,uint64_t address);
static const module141 *feature_module1413;

typedef void (MS *driver_work_callback1413)(wdm1413_device_object *,void *);
static struct {
 const module141 *module;
 wdm1413_device_object *device;
 driver_work_callback1413 callback;
 void *context;
 HANDLE thread;
 unsigned allocated,owner;
 int32_t error;
} driver_work1413;

/* A WDM file exists for one invocation of the private synchronous route. */
static wdm1413_file_object *driver_file1413;

typedef struct driver_power_wait1413 {
 wdm1413_irp *request;
 HANDLE event;
 unsigned completed;
} driver_power_wait1413;
static driver_power_wait1413 driver_power_waits1413[16];

static void MS driver_complete1413(wdm1413_irp *request,uint8_t boost){
 (void)boost;
 lock_enter142(&driver_request_lock1413);
 if(request&&request==driver_request1413)++driver_completed1413;
 if(request&&request==driver_wmi_request1413)++driver_wmi_completions1413;
 for(unsigned i=0;request&&i<16;i++){
  driver_power_wait1413 *wait=&driver_power_waits1413[i];
  if(wait->request!=request)continue;
  if(!wait->completed++){
   int64_t error=(int64_t)sys8(W8_SYS_SYNC_OPERATION,wait->event,1,0,0,0);
   if(error){
    print8("Private driver power event signal status: ");
    number8((uint32_t)error);
    print8("\n");
    fail8("Private driver power completion could not be signaled.");
   }
  }
  break;
 }
 lock_leave142(&driver_request_lock1413);
}
/* The private driver runs at user privilege. This lock serializes the
 * WDM cancel handoff without changing CPU interrupt priority. */
static void MS driver_cancel_acquire1413(uint8_t *level){
 lock_enter142(&driver_cancel_lock1413);
 *level=0;
}
static void MS driver_cancel_release1413(uint8_t level){
 (void)level;
 lock_leave142(&driver_cancel_lock1413);
}
static uintptr_t driver_cancel_mark1413(wdm1413_irp *request,uint8_t level){
 __atomic_store_n(&request->cancel,1,__ATOMIC_RELEASE);
 uintptr_t callback=__atomic_exchange_n(&request->cancel_routine,0,__ATOMIC_ACQ_REL);
 if(callback)request->cancel_irql=level;
 return callback;
}

static unsigned driver_cancel_invoke1413(const module141 *module,uintptr_t callback,
 wdm1413_device_object *device,wdm1413_irp *request){
 if(!callback||!driver_callback1413(module,callback))return 0;
 ((void(MS*)(wdm1413_device_object *,wdm1413_irp *))callback)(device,request);
 return 1;
}

int pe8_driver_cancel1413(unsigned owner){
 // The WDF dispatcher invokes its own cancel callback on the owning thread.
 uint64_t expected=owner;
 if(owner&&__atomic_compare_exchange_n(&driver_wdf_cancel_owner1413,&expected,
      WDF_CANCEL_SIGNALED1413|owner,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))return 1;
 // Keep the driver and request live until the callback has returned, even
 // when the callback releases the cancel lock and completes the request.
 lock_enter142(&driver_cancel_call_lock1413);
 uint8_t level;
 driver_cancel_acquire1413(&level);
 lock_enter142(&driver_request_lock1413);
 wdm1413_irp *request=driver_request1413;
 int marked=request&&owner&&driver_pending_owner1413==owner&&!driver_completed1413&&
     !__atomic_load_n(&request->cancel,__ATOMIC_ACQUIRE);
 uintptr_t callback=marked?driver_cancel_mark1413(request,level):0;
 lock_leave142(&driver_request_lock1413);
 driver_cancel_invoke1413(driver_work1413.module,callback,driver_work1413.device,request);
 if(__atomic_load_n(&driver_cancel_lock1413.owner,__ATOMIC_RELAXED)==tid142())
  driver_cancel_release1413(level);
 lock_leave142(&driver_cancel_call_lock1413);
 return marked;
}
static void *MS driver_work_allocate1413(wdm1413_device_object *device){
 if(tid142()!=driver_work1413.owner||!device||device!=driver_work1413.device||
    driver_work1413.thread||driver_work1413.allocated)return 0;
 driver_work1413.allocated=1;
 return &driver_work1413;
}
static void MS driver_work_free1413(void *item){
 if(item==&driver_work1413)__atomic_store_n(&driver_work1413.allocated,0,__ATOMIC_RELAXED);
}
static unsigned MS driver_work_run1413(void *unused){
 (void)unused;
 driver_work1413.callback(driver_work1413.device,driver_work1413.context);
 return 0;
}
static void MS driver_work_queue1413(void *item,driver_work_callback1413 callback,
                                      unsigned queue,void *context){
 if(tid142()!=driver_work1413.owner)return;
 if(item!=&driver_work1413||queue!=1||driver_work1413.thread||
    !driver_work1413.allocated||!driver_callback1413(driver_work1413.module,(uintptr_t)callback)){
  driver_work1413.error=(int32_t)0xc000000du;
  return;
 }
 driver_work1413.callback=callback;
 driver_work1413.context=context;
 driver_work1413.thread=driver_worker_start1413(driver_work_run1413,0);
 if(!driver_work1413.thread)driver_work1413.error=(int32_t)0xc000009au;
}
static size_t MS driver_compare_memory1413(const void *left,const void *right,size_t length){
 const unsigned char *a=left,*b=right;
 size_t matched=0;
 while(matched<length&&a[matched]==b[matched])++matched;
 return matched;
}
static void MS driver_string_init1413(wdm1413_unicode_string *string,const uint16_t *source){
 uint16_t units=0;
 if(source)while(units<32766&&source[units])++units;
 *string=(wdm1413_unicode_string){.length=units*2,
  .maximum_length=source?units*2+2:0,.buffer=(uintptr_t)source};
}
static void MS driver_string_copy1413(wdm1413_unicode_string *destination,
                                      const wdm1413_unicode_string *source){
 uint16_t bytes=source?source->length:0;
 if(bytes>destination->maximum_length)bytes=destination->maximum_length;
 if(bytes)memmove((void *)(uintptr_t)destination->buffer,
                  (const void *)(uintptr_t)source->buffer,bytes);
 destination->length=bytes;
}
static void MS driver_remove_init1413(wdm1413_remove_lock *lock,uint32_t tag,
                                      uint32_t max_minutes,uint32_t high_water,uint32_t bytes){
 (void)tag;(void)max_minutes;(void)high_water;
 if(bytes!=sizeof(*lock))return;
 memset(lock,0,sizeof(*lock));
 wdm1413_remove_init(lock);
}
static int32_t MS driver_remove_acquire1413(wdm1413_remove_lock *lock,void *tag,
                                            const char *file,uint32_t line,uint32_t bytes){
 (void)tag;(void)file;(void)line;
 if(bytes!=sizeof(*lock))return (int32_t)0xc000000du;
 return wdm1413_remove_acquire(lock)?0:(int32_t)0xc0000056u;
}
static void MS driver_remove_release1413(wdm1413_remove_lock *lock,void *tag,uint32_t bytes){
 (void)tag;
 if(bytes==sizeof(*lock))(void)wdm1413_remove_release(lock);
}
static void MS driver_remove_wait1413(wdm1413_remove_lock *lock,void *tag,uint32_t bytes){
 if(bytes!=sizeof(*lock))return;
 (void)tag;
 if(wdm1413_remove_close(lock,1))return;
 while(__atomic_load_n(&lock->state,__ATOMIC_ACQUIRE)!=1)sys8(W8_SYS_SLEEP,1,0,0,0,0);
}
static void MS driver_fast_mutex_acquire1413(wdm1413_fast_mutex_state *lock){
 uint64_t thread=tid142();
 if(!lock||((uintptr_t)lock&7)||!thread||
    sys8(W8_SYS_ACCESS,(uintptr_t)lock,sizeof(*lock),2,0,0))
  fail8("Invalid private driver fast mutex.");
 while(!wdm1413_fast_mutex_try(lock,thread)){
  if(__atomic_load_n(&lock->owner,__ATOMIC_RELAXED)==thread)
   fail8("Recursive private driver fast mutex acquisition.");
  sys8(W8_SYS_SLEEP,1,0,0,0,0);
 }
}
static void MS driver_fast_mutex_release1413(wdm1413_fast_mutex_state *lock){
 uint64_t thread=tid142();
 if(!lock||((uintptr_t)lock&7)||!thread||
    sys8(W8_SYS_ACCESS,(uintptr_t)lock,sizeof(*lock),2,0,0)||
    !wdm1413_fast_mutex_release(lock,thread))
  fail8("Private driver fast mutex released without ownership.");
}
static void MS driver_fast_mutex_acquire_safe1413(wdm1413_fast_mutex_state *lock){
 if(sys8(W8_SYS_WDM_SPIN1413,W8_FAST_MUTEX_ENTER1413,0,0,0,0))
  fail8("Private fast mutex cannot raise the thread execution level.");
 driver_fast_mutex_acquire1413(lock);
}

static void MS driver_fast_mutex_release_safe1413(wdm1413_fast_mutex_state *lock){
 driver_fast_mutex_release1413(lock);
 if(sys8(W8_SYS_WDM_SPIN1413,W8_FAST_MUTEX_LEAVE1413,0,0,0,0))
  fail8("Private fast mutex cannot restore the thread execution level.");
}

/* Guarded and fast mutexes share APC-level exclusion in the Windows 8+ ABI.
 * Initialize the guarded object's dispatcher header and empty wait list. */
static void MS driver_guarded_mutex_init1413(void *object){
 enum {guarded_header_bytes=0x30};
 if(!object||((uintptr_t)object&7)||
    sys8(W8_SYS_WDM_SPIN1413,W8_SPIN_LEVEL1413,0,0,0,0)>1||
    sys8(W8_SYS_ACCESS,(uintptr_t)object,guarded_header_bytes,2,0,0))
  fail8("Invalid private guarded mutex storage.");
 uint8_t *bytes=object;
 uintptr_t list=(uintptr_t)(bytes+0x20);
 memset(bytes,0,guarded_header_bytes);
 ((wdm1413_fast_mutex_state *)object)->count=1;
 bytes[0x18]=1;
 bytes[0x1a]=6;
 memcpy(bytes+0x20,&list,sizeof(list));
 memcpy(bytes+0x28,&list,sizeof(list));
}

static int MS driver_seh1413(w8_exception_record142 *record,uint64_t frame,w8_context142 *context,void *dispatcher){
 return seh_c_specific142(record,frame,context,dispatcher);
}
static void *driver_import1413(const char *dll,const char *name,unsigned ordinal);
static void *MS driver_routine_address1413(const wdm1413_unicode_string *source){
 if(!source||sys8(W8_SYS_ACCESS,(uintptr_t)source,sizeof(*source),1,0,0))return 0;
 wdm1413_unicode_string name=*source;
 char symbol[96];
 unsigned count=name.length/sizeof(uint16_t);
 if(!count||count>=sizeof(symbol)||(name.length&1)||name.length>name.maximum_length||
    !name.buffer||sys8(W8_SYS_ACCESS,name.buffer,name.length,1,0,0))return 0;
 const uint16_t *characters=(const void *)(uintptr_t)name.buffer;
 for(unsigned i=0;i<count;++i){
  uint16_t ch=characters[i];
  if(!((ch>='A'&&ch<='Z')||(ch>='a'&&ch<='z')||(ch>='0'&&ch<='9')||ch=='_'))return 0;
  symbol[i]=(char)ch;
 }
 symbol[count]=0;
 void *routine=driver_import1413("ntoskrnl.exe",symbol,0);
 if(!routine){print8("Unresolved driver routine: ");print8(symbol);print8("\n");}
 return routine;
}
static int32_t MS driver_guid_from_string1413(const wdm1413_unicode_string *source,void *destination){
 const int32_t invalid=(int32_t)0xc000000du;
 if(!source||!destination||
    sys8(W8_SYS_ACCESS,(uintptr_t)source,sizeof(*source),1,0,0)||
    sys8(W8_SYS_ACCESS,(uintptr_t)destination,16,2,0,0))return invalid;
 wdm1413_unicode_string text=*source;
 const uint16_t *characters=(const uint16_t *)(uintptr_t)text.buffer;
 if(!characters||text.length<76||(text.length&1)||text.length>text.maximum_length||
    sys8(W8_SYS_ACCESS,text.buffer,text.length,1,0,0))return invalid;
 uint8_t guid[16];
 if((text.length>76&&characters[38])||!win_guid_parse(characters,38,guid))return invalid;
 memcpy(destination,guid,sizeof(guid));
 return 0;
}
static const uint8_t *driver_descriptor_start1413(const uint8_t *buffer,uint32_t total,const void *start){
 uintptr_t base=(uintptr_t)buffer,position=(uintptr_t)start;
 if(!buffer||total<2||position<base||position-base>=total||
    sys8(W8_SYS_ACCESS,base,total,1,0,0))return 0;
 return buffer+(position-base);
}
static const void *MS driver_parse_descriptors1413(const uint8_t *buffer,uint32_t total,
                                                  const void *start,int32_t type){
 const uint8_t *descriptor=driver_descriptor_start1413(buffer,total,start);
 if(!descriptor||type<0||type>255)return 0;
 const uint8_t *end=buffer+total;
 while(descriptor<end){
  unsigned length=usb_descriptor_length(descriptor,(size_t)(end-descriptor));
  if(!length)return 0;
  if(descriptor[1]==type)return descriptor;
  descriptor+=length;
 }
 return 0;
}
static const void *MS driver_parse_configuration1413(const uint8_t *buffer,const void *start,
                                                     int32_t number,int32_t alternate,int32_t class_code,
                                                     int32_t subclass,int32_t protocol){
 if(!buffer||sys8(W8_SYS_ACCESS,(uintptr_t)buffer,9,1,0,0)||buffer[0]<9||buffer[1]!=2)return 0;
 uint32_t total=buffer[2]|((uint32_t)buffer[3]<<8);
 if(total<buffer[0])return 0;
 const uint8_t *descriptor=driver_descriptor_start1413(buffer,total,start);
 if(!descriptor)return 0;
 const uint8_t *end=buffer+total;
 while(descriptor<end){
  unsigned length=usb_descriptor_length(descriptor,(size_t)(end-descriptor));
  if(!length)return 0;
  if(descriptor[1]==4&&length>=9&&(number==-1||descriptor[2]==number)&&
     (alternate==-1||descriptor[3]==alternate)&&(class_code==-1||descriptor[5]==class_code)&&
     (subclass==-1||descriptor[6]==subclass)&&(protocol==-1||descriptor[7]==protocol))
   return descriptor;
  descriptor+=length;
 }
 return 0;
}
/* Driver events keep their signal state and wait queues in kernel objects. */
typedef void (MS *driver_dpc_routine1413)(void *,void *,void *,void *);
typedef struct {void *object,*context;driver_dpc_routine1413 routine;void *argument1,*argument2;unsigned queued;} driver_dpc1413;
typedef struct {void *object;HANDLE handle;unsigned kind;uint64_t deadline;driver_dpc1413 *dpc;} driver_dispatch1413;
static driver_dispatch1413 driver_events1413[16];
static driver_dpc1413 driver_dpcs1413[16];
static struct {HANDLE wake,thread;unsigned stopping;uint64_t spin,executing;} driver_dpc_worker1413;
static void MS driver_spin_initialize1413(uint64_t *lock);
static uint8_t MS driver_spin_acquire1413(uint64_t *lock);
static void MS driver_spin_release1413(uint64_t *lock,uint8_t previous);
static uint8_t MS driver_execution_level1413(void);
static lock142 driver_event_lock1413;

/* The caller holds driver_event_lock1413. */
static driver_dispatch1413 *driver_dispatch_find1413(const void *object,unsigned kind){
 if(object)for(unsigned i=0;i<16;++i)
  if(driver_events1413[i].handle&&driver_events1413[i].object==object&&
     (!kind||driver_events1413[i].kind==kind))return &driver_events1413[i];
 return 0;
}

static HANDLE driver_dispatch_handle1413(const void *object,unsigned kind){
 lock_enter142(&driver_event_lock1413);
 driver_dispatch1413 *slot=driver_dispatch_find1413(object,kind);
 HANDLE handle=slot?slot->handle:0;
 lock_leave142(&driver_event_lock1413);
 return handle;
}

static void driver_dpc_wake1413(void){
 if(driver_dpc_worker1413.wake&&
    sys8(W8_SYS_SYNC_OPERATION,driver_dpc_worker1413.wake,1,0,0,0))
  fail8("Private DPC worker could not be signaled.");
}

static unsigned MS driver_dpc_run1413(void *unused){
 (void)unused;
 for(;;){
  lock_enter142(&driver_event_lock1413);
  if(driver_dpc_worker1413.stopping){
   lock_leave142(&driver_event_lock1413);
   return 0;
  }
  uint64_t deadline=UINT64_MAX,now=sys8(W8_SYS_TIME,0,0,0,0,0);
  driver_dispatch1413 *ready=0;
  driver_dpc1413 *queued=0;
  for(unsigned i=0;i<16;++i)if(driver_dpcs1413[i].object&&driver_dpcs1413[i].queued){queued=&driver_dpcs1413[i];break;}
  if(queued){
   driver_dpc1413 dpc=*queued;
   queued->queued=0;
   lock_leave142(&driver_event_lock1413);
   uint8_t level=driver_spin_acquire1413(&driver_dpc_worker1413.spin);
   __atomic_store_n(&driver_dpc_worker1413.executing,tid142(),__ATOMIC_RELEASE);
   dpc.routine(dpc.object,dpc.context,dpc.argument1,dpc.argument2);
   __atomic_store_n(&driver_dpc_worker1413.executing,0,__ATOMIC_RELEASE);
   driver_spin_release1413(&driver_dpc_worker1413.spin,level);
   continue;
  }
  for(unsigned i=0;i<16;i++){
   driver_dispatch1413 *slot=&driver_events1413[i];
   if(slot->dpc&&slot->deadline<deadline){ready=slot;deadline=slot->deadline;}
  }
  if(ready&&deadline<=now){
   driver_dpc1413 dpc=*ready->dpc;
   driver_dpc1413 *timer_dpc=ready->dpc;
   ready->dpc=0;
   if(timer_dpc->queued){lock_leave142(&driver_event_lock1413);continue;}
   lock_leave142(&driver_event_lock1413);
   uint8_t level=driver_spin_acquire1413(&driver_dpc_worker1413.spin);
   __atomic_store_n(&driver_dpc_worker1413.executing,tid142(),__ATOMIC_RELEASE);
   dpc.routine(dpc.object,dpc.context,0,0);
   __atomic_store_n(&driver_dpc_worker1413.executing,0,__ATOMIC_RELEASE);
   driver_spin_release1413(&driver_dpc_worker1413.spin,level);
   continue;
  }
  uint64_t delay=deadline-now;
  w8_wait_request142 request={.handles={driver_dpc_worker1413.wake},.count=1,
   .timeout=deadline==UINT64_MAX?UINT32_MAX:delay>=UINT32_MAX?UINT32_MAX-1:(uint32_t)delay};
  lock_leave142(&driver_event_lock1413);
  int64_t result=(int64_t)sys8(W8_SYS_WAIT_OBJECTS,(uintptr_t)&request,0,0,0,0);
  if(result!=0&&result!=258)fail8("Private DPC worker wait failed.");
 }
}

static void driver_dpc_start1413(void){
 if(driver_dpc_worker1413.thread)return;
 w8_sync_request142 request={.kind=1,.maximum=1};
 w8_sync_result142 result={0};
 if(sys8(W8_SYS_SYNC_CREATE,(uintptr_t)&request,(uintptr_t)&result,0,0,0))
  fail8("Could not allocate private DPC worker event.");
 driver_dpc_worker1413.wake=result.handle;
 driver_spin_initialize1413(&driver_dpc_worker1413.spin);
 driver_dpc_worker1413.thread=driver_worker_start1413(driver_dpc_run1413,0);
 if(!driver_dpc_worker1413.thread)fail8("Could not start private DPC worker.");
}

static void driver_dpc_stop1413(void){
 lock_enter142(&driver_event_lock1413);
 driver_dpc_worker1413.stopping=1;
 HANDLE thread=driver_dpc_worker1413.thread;
 driver_dpc_wake1413();
 lock_leave142(&driver_event_lock1413);
 if(thread){
  driver_worker_join1413(thread);
  if(sys8(W8_SYS_SYNC_CLOSE,driver_dpc_worker1413.wake,0,0,0,0))
   fail8("Could not close private DPC worker event.");
  driver_dpc_worker1413.thread=driver_dpc_worker1413.wake=0;
 }
}

static void MS driver_dpc_init1413(void *object,driver_dpc_routine1413 routine,void *context){
 if(!object||((uintptr_t)object&7)||sys8(W8_SYS_ACCESS,(uintptr_t)object,64,2,0,0)||
    !driver_callback1413(feature_module1413,(uintptr_t)routine))
  fail8("Invalid private DPC initialization.");
 lock_enter142(&driver_event_lock1413);
 for(unsigned i=0;i<16;++i){
  if(driver_dpcs1413[i].object==object)fail8("Private DPC already initialized.");
  if(!driver_dpcs1413[i].object){
   driver_dpcs1413[i]=(driver_dpc1413){.object=object,.context=context,.routine=routine};
   lock_leave142(&driver_event_lock1413);
   return;
  }
 }
 fail8("Private DPC quota exhausted.");
}

static uint8_t MS driver_dpc_insert1413(void *object,void *argument1,void *argument2){
 lock_enter142(&driver_event_lock1413);
 driver_dpc1413 *dpc=0;
 for(unsigned i=0;i<16;++i)if(driver_dpcs1413[i].object==object){dpc=&driver_dpcs1413[i];break;}
 if(!dpc)fail8("Invalid private DPC queue request.");
 if(dpc->queued){lock_leave142(&driver_event_lock1413);return 0;}
 driver_dpc_start1413();
 dpc->argument1=argument1;
 dpc->argument2=argument2;
 dpc->queued=1;
 driver_dpc_wake1413();
 lock_leave142(&driver_event_lock1413);
 return 1;
}

static uint8_t MS driver_is_executing_dpc1413(void){
 return __atomic_load_n(&driver_dpc_worker1413.executing,__ATOMIC_ACQUIRE)==tid142();
}

static void driver_dispatch_init1413(void *object,unsigned type,unsigned kind,uint8_t initial){
 if(!object||((uintptr_t)object&7)||type>1||
    sys8(W8_SYS_ACCESS,(uintptr_t)object,kind==1?24:64,2,0,0))
  fail8("Invalid private driver dispatcher object.");
 lock_enter142(&driver_event_lock1413);
 unsigned slot=16;
 for(unsigned i=0;i<16;++i){
  if(driver_events1413[i].object==object){slot=i;break;}
  if(slot==16&&!driver_events1413[i].handle)slot=i;
 }
 if(slot==16)fail8("Private driver event quota exhausted.");
 if(driver_events1413[slot].handle)
  sys8(W8_SYS_SYNC_CLOSE,driver_events1413[slot].handle,0,0,0,0);
 w8_sync_request142 request={.kind=kind,.manual=type==0,.count=initial!=0,.maximum=1};
 w8_sync_result142 result={0};
 if(sys8(W8_SYS_SYNC_CREATE,(uintptr_t)&request,(uintptr_t)&result,0,0,0))
  fail8("Could not allocate private driver event.");
 driver_events1413[slot]=(driver_dispatch1413){.object=object,.handle=result.handle,.kind=kind};
 driver_dpc_wake1413();
 lock_leave142(&driver_event_lock1413);
}

static void MS driver_event_init1413(void *object,unsigned type,uint8_t initial){
 driver_dispatch_init1413(object,type,1,initial);
}

static void MS driver_timer_initialize_ex1413(void *object,unsigned type){
 driver_dispatch_init1413(object,type,3,0);
}

static void MS driver_timer_initialize1413(void *object){
 driver_timer_initialize_ex1413(object,0);
}

static uint8_t MS driver_timer_set1413(void *object,int64_t due,const void *dpc){

 uint64_t now=sys8(W8_SYS_TIME,0,0,0,0,0);
 uint64_t clock=due>0?sys8(W8_SYS_TIME,1,0,0,0,0):0;
 uint64_t units=due<0?(uint64_t)(-(due+1))+1:
                (uint64_t)due>clock?(uint64_t)due-clock:0;
 uint64_t delay=units/10000+(units%10000!=0);
 if(delay>UINT64_MAX-now)fail8("Private driver timer deadline overflow.");
 lock_enter142(&driver_event_lock1413);
 driver_dispatch1413 *slot=driver_dispatch_find1413(object,3);
 if(!slot)fail8("Invalid private timer.");
 driver_dpc1413 *callback=0;
 if(dpc){
  for(unsigned i=0;i<16;++i)if(driver_dpcs1413[i].object==dpc){callback=&driver_dpcs1413[i];break;}
  if(!callback||driver_dpc_worker1413.stopping)fail8("Invalid private timer DPC.");
  for(unsigned i=0;i<16;++i)
   if(&driver_events1413[i]!=slot&&driver_events1413[i].dpc==callback)
    fail8("Private DPC is already assigned to another timer.");
  driver_dpc_start1413();
 }
 int64_t previous=(int64_t)sys8(W8_SYS_SYNC_OPERATION,slot->handle,W8_SYNC_TIMER_REPLACE1413,now+delay,0,0);
 if(previous<0)fail8("Private driver timer could not be armed.");
 slot->deadline=now+delay;
 slot->dpc=callback;
 driver_dpc_wake1413();
 lock_leave142(&driver_event_lock1413);
 return (uint8_t)previous;
}

static uint8_t MS driver_timer_cancel1413(void *object){
 lock_enter142(&driver_event_lock1413);
 driver_dispatch1413 *slot=driver_dispatch_find1413(object,3);
 if(!slot)fail8("Invalid private timer cancellation.");
 int64_t previous=(int64_t)sys8(W8_SYS_SYNC_OPERATION,slot->handle,W8_SYNC_TIMER_CANCEL1413,0,0,0);
 if(previous<0)fail8("Invalid private driver timer cancellation.");
 if(previous)slot->dpc=0;
 driver_dpc_wake1413();
 lock_leave142(&driver_event_lock1413);
 return (uint8_t)previous;
}

static int32_t MS driver_event_set1413(void *object,int32_t increment,uint8_t wait){
 HANDLE handle=driver_dispatch_handle1413(object,1);
 int32_t previous=0;
 unsigned dpc_level=driver_execution_level1413()==2;
 if(increment||wait||!handle)fail8("Unsupported private driver event signal.");
 if(dpc_level){
  int64_t result=(int64_t)sys8(W8_SYS_SYNC_OPERATION,handle,1,0,1,0);
  if(result<0)fail8("Private DPC event signal failed.");
  return (int32_t)result;
 }
 int64_t result=(int64_t)sys8(W8_SYS_SYNC_OPERATION,handle,1,(uintptr_t)&previous,0,0);
 if(result<0)fail8("Private driver event signal failed.");
 return previous;
}

static int32_t MS driver_event_reset1413(void *object){
 HANDLE handle=driver_dispatch_handle1413(object,1);
 int32_t previous=0;
 if(!handle||sys8(W8_SYS_SYNC_OPERATION,handle,2,(uintptr_t)&previous,0,0))
  fail8("Invalid private driver event reset.");
 return previous;
}

static void MS driver_event_clear1413(void *object){(void)driver_event_reset1413(object);}

static void MS driver_mutex_init1413(void *object,unsigned level){
 (void)level;
 driver_dispatch_init1413(object,0,4,0);
}

static int32_t MS driver_mutex_release1413(void *object,uint8_t wait){
 if(wait)fail8("Unsupported private mutex release-and-wait mode.");
 HANDLE handle=driver_dispatch_handle1413(object,4);
 if(!handle)fail8("Invalid private driver mutex release.");
 int64_t previous=(int64_t)sys8(W8_SYS_SYNC_OPERATION,handle,6,0,0,0);
 if(previous<0)fail8("Private driver mutex released without ownership.");
 return (int32_t)previous;
}

static int32_t MS driver_event_wait1413(void *object,unsigned reason,int8_t mode,
                                     uint8_t alertable,const int64_t *timeout){
 (void)reason;
 HANDLE handle=driver_dispatch_handle1413(object,0);
 if(!handle||mode||alertable)return (int32_t)0xc00000bbu;
 uint32_t milliseconds=UINT32_MAX;
 if(timeout){
  if(sys8(W8_SYS_ACCESS,(uintptr_t)timeout,sizeof(*timeout),1,0,0))
   return (int32_t)0xc0000005u;
  int64_t limit;
  memcpy(&limit,timeout,sizeof(limit));
  uint64_t now=limit>0?sys8(W8_SYS_TIME,1,0,0,0,0):0;
  uint64_t units=limit<0?(uint64_t)(-(limit+1))+1:
                 (uint64_t)limit>now?(uint64_t)limit-now:0;
  uint64_t delay=units/10000+(units%10000!=0);
  if(delay>=UINT32_MAX)return (int32_t)0xc000000du;
  milliseconds=(uint32_t)delay;
 }
 w8_wait_request142 request={.handles={handle},.count=1,.timeout=milliseconds};
 int64_t result=(int64_t)sys8(W8_SYS_WAIT_OBJECTS,(uintptr_t)&request,0,0,0,0);
 return result==0||result==258?(int32_t)result:(int32_t)0xc0000008u;
}

static void MS driver_enter_critical_region1413(void){
 if(sys8(W8_SYS_PROCESSES148,0,W8_PROCESS_CRITICAL_REGION1413,0,0,0))
  fail8("Private driver critical region could not be entered.");
}

static void MS driver_leave_critical_region1413(void){
 if(sys8(W8_SYS_PROCESSES148,1,W8_PROCESS_CRITICAL_REGION1413,0,0,0))
  fail8("Unbalanced private driver critical region.");
}

static uint8_t MS driver_apcs_disabled1413(void){
 return sys8(W8_SYS_WDM_SPIN1413,W8_SPIN_LEVEL1413,0,0,0,0)!=0||
        sys8(W8_SYS_PROCESSES148,2,W8_PROCESS_CRITICAL_REGION1413,0,0,0)==1;
}

/* A set low bit owns the lock. Shared owners are counted in units of 16.
 * The private adapter parks contenders without storing host wait pointers
 * in the driver's lock word. */
static void driver_push_check1413(uint64_t *lock,unsigned flags){
 if(!lock||((uintptr_t)lock&7)||flags||
    sys8(W8_SYS_WDM_SPIN1413,W8_SPIN_LEVEL1413,0,0,0,0)>1)
  fail8("Invalid private executive push lock operation.");
}

static uint8_t MS driver_push_try_exclusive1413(uint64_t *lock,unsigned flags){
 driver_push_check1413(lock,flags);
 uint64_t value=0;
 return __atomic_compare_exchange_n(lock,&value,1,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED);
}

static void driver_push_acquire1413(uint64_t *lock,unsigned flags,unsigned shared){
 driver_push_check1413(lock,flags);
 uint64_t value=__atomic_load_n(lock,__ATOMIC_RELAXED);
 for(;;){
  if(!value||(shared&&value>1)){
   if(value>=UINT32_MAX-16u)fail8("Private executive push lock reader count exceeded its limit.");
   uint64_t next=shared?((value+16)|1):1;
   if(__atomic_compare_exchange_n(lock,&value,next,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED))return;
   continue;
  }
  if((int64_t)sys8(W8_SYS_PARK,(uintptr_t)lock,(uint32_t)value,UINT32_MAX,0,0)<0)
   fail8("Private executive push lock wait failed.");
  value=__atomic_load_n(lock,__ATOMIC_RELAXED);
 }
}

static void driver_push_release1413(uint64_t *lock,unsigned flags,unsigned shared){
 driver_push_check1413(lock,flags);
 uint64_t value=__atomic_load_n(lock,__ATOMIC_RELAXED);
 for(;;){
  if(shared?((value&15)!=1||value<17):value!=1)
   fail8("Private executive push lock release has no matching acquisition.");
  uint64_t next=shared&&value>17?value-16:0;
  if(!__atomic_compare_exchange_n(lock,&value,next,0,__ATOMIC_RELEASE,__ATOMIC_RELAXED))continue;
  if(!next)sys8(W8_SYS_WAKE,(uintptr_t)lock,UINT32_MAX,0,0,0);
  return;
 }
}

static void MS driver_push_acquire_exclusive1413(uint64_t *lock,unsigned flags){
 driver_push_acquire1413(lock,flags,0);
}
static void MS driver_push_acquire_shared1413(uint64_t *lock,unsigned flags){
 driver_push_acquire1413(lock,flags,1);
}
static void MS driver_push_release_exclusive1413(uint64_t *lock,unsigned flags){
 driver_push_release1413(lock,flags,0);
}
static void MS driver_push_release_shared1413(uint64_t *lock,unsigned flags){
 driver_push_release1413(lock,flags,1);
}

static void MS driver_spin_initialize1413(uint64_t *lock){
 if(sys8(W8_SYS_WDM_SPIN1413,W8_SPIN_INITIALIZE1413,(uintptr_t)lock,0,0,0))
  fail8("Invalid private WDM spin lock initialization.");
}

static uint8_t MS driver_spin_acquire1413(uint64_t *lock){
 int64_t previous=(int64_t)sys8(W8_SYS_WDM_SPIN1413,W8_SPIN_ACQUIRE1413,(uintptr_t)lock,0,0,0);
 if(previous<0)fail8("Invalid private WDM spin lock acquisition.");
 return (uint8_t)previous;
}

static void MS driver_spin_release1413(uint64_t *lock,uint8_t previous){
 if(sys8(W8_SYS_WDM_SPIN1413,W8_SPIN_RELEASE1413,(uintptr_t)lock,previous,0,0))
  fail8("Invalid private WDM spin lock release.");
}

static uint8_t driver_ex_spin_acquire1413(uint32_t *lock,unsigned operation,unsigned at_dpc){
 int64_t previous=(int64_t)sys8(W8_SYS_WDM_SPIN1413,operation,(uintptr_t)lock,at_dpc,0,0);
 if(previous<0)fail8("Invalid private executive spin lock acquisition.");
 return (uint8_t)previous;
}

static void driver_ex_spin_release1413(uint32_t *lock,unsigned operation,uint8_t previous){
 if(sys8(W8_SYS_WDM_SPIN1413,operation,(uintptr_t)lock,previous,0,0))
  fail8("Invalid private executive spin lock release.");
}

static uint8_t MS driver_ex_spin_shared1413(uint32_t *lock){
 return driver_ex_spin_acquire1413(lock,W8_SPIN_SHARED_ACQUIRE1413,0);
}
static uint8_t MS driver_ex_spin_exclusive1413(uint32_t *lock){
 return driver_ex_spin_acquire1413(lock,W8_SPIN_EXCLUSIVE_ACQUIRE1413,0);
}
static void MS driver_ex_spin_shared_dpc1413(uint32_t *lock){
 driver_ex_spin_acquire1413(lock,W8_SPIN_SHARED_ACQUIRE1413,1);
}
static void MS driver_ex_spin_release_shared1413(uint32_t *lock,uint8_t previous){
 driver_ex_spin_release1413(lock,W8_SPIN_SHARED_RELEASE1413,previous);
}
static void MS driver_ex_spin_release_exclusive1413(uint32_t *lock,uint8_t previous){
 driver_ex_spin_release1413(lock,W8_SPIN_EXCLUSIVE_RELEASE1413,previous);
}
static void MS driver_ex_spin_release_shared_dpc1413(uint32_t *lock){
 driver_ex_spin_release1413(lock,W8_SPIN_SHARED_RELEASE1413,2);
}

static uint8_t MS driver_execution_level1413(void){
 return (uint8_t)sys8(W8_SYS_WDM_SPIN1413,W8_SPIN_LEVEL1413,0,0,0,0);
}

static unsigned driver_origin_pid1413(const wdm1413_irp *request){
 lock_enter142(&driver_request_lock1413);
 unsigned pid=request&&request==driver_request1413?driver_requestor_pid1413:0;
 lock_leave142(&driver_request_lock1413);
 return pid;
}

/* The process object is opaque to the driver. Its identity is backed by the
 * kernel's active app process, the only origin for private control requests. */
static const uint8_t driver_process_object1413;
static char driver_process_image1413[16];

static const char *MS driver_process_image_name1413(const void *process){
 return process==&driver_process_object1413?driver_process_image1413:0;
}


static const void *MS driver_requestor_process1413(const wdm1413_irp *request){
 return driver_origin_pid1413(request)?&driver_process_object1413:0;
}

static const void *MS driver_initiator_process1413(const void *file){
 (void)file;
 /* Private opens are issued directly in the owning app. There is no
  * different, delegated creator attached to a file object. */
 return 0;
}

static uintptr_t MS driver_current_pid1413(void){
 return sys8(W8_SYS_PROCESS_ID,UINT64_MAX,0,0,0,0);
}

static uintptr_t MS driver_current_tid1413(void){return tid142();}

static uintptr_t MS driver_process_pid1413(const void *process){
 return process==&driver_process_object1413?driver_current_pid1413():0;
}

static const uint8_t driver_token_object1413;
static unsigned driver_token_refs1413;
static lock142 driver_token_lock1413;

static const void *MS driver_reference_primary_token1413(const void *process){
 if(process!=&driver_process_object1413||driver_execution_level1413()||
    (int64_t)sys8(W8_SYS_SECURITY148,0,0,0,0,0)<0)return 0;
 lock_enter142(&driver_token_lock1413);
 unsigned available=driver_token_refs1413!=UINT32_MAX;
 if(available)++driver_token_refs1413;
 lock_leave142(&driver_token_lock1413);
 return available?&driver_token_object1413:0;
}

static void MS driver_dereference_primary_token1413(const void *token){
 lock_enter142(&driver_token_lock1413);
 if(token!=&driver_token_object1413||!driver_token_refs1413)
  fail8("Unbalanced private WDM token reference.");
 --driver_token_refs1413;
 lock_leave142(&driver_token_lock1413);
}

static int32_t MS driver_query_token_session1413(const void *token,uint32_t *session){
 if(driver_execution_level1413()>1||!session||
    sys8(W8_SYS_ACCESS,(uintptr_t)session,sizeof(*session),2,0,0))return (int32_t)0xc000000du;
 lock_enter142(&driver_token_lock1413);
 int32_t status=(int32_t)0xc0000008u;
 if(token==&driver_token_object1413&&driver_token_refs1413){
  uint32_t value=UINT32_MAX;
  if(sys8(W8_SYS_PROCESSES148,driver_current_pid1413(),7,(uintptr_t)&value,0,0))
   status=(int32_t)0xc0000001u;
  else{*session=value;status=0;}
 }
 lock_leave142(&driver_token_lock1413);
 return status;
}

/* No kernel shim database is installed. Match the disabled provider's
 * STATUS_NOT_FOUND contract without inspecting or writing caller buffers. */
static int32_t MS driver_shim_device_flags1413(const void *device_id,const void *provider,
                                              uint64_t *flags){
 (void)device_id;(void)provider;(void)flags;
 return (int32_t)0xc0000225u;
}

static int32_t MS driver_activity_control1413(unsigned operation,void *activity){
 unsigned (MS *control)(unsigned,void *)=resolve8("advapi32.dll","EventActivityIdControl",0);
 if(!control||driver_execution_level1413()>1)return (int32_t)0xc00000bbu;
 unsigned result=control(operation,activity);
 if(result==87)return (int32_t)0xc000000du;
 if(result==8)return (int32_t)0xc000009au;
 return (int32_t)result;
}

/* Private drivers run with the app token, which has no native Windows
 * privileges. The guest's PreviousMode argument cannot elevate that token. */
static uint8_t MS driver_check_privilege1413(uint64_t privilege,int8_t previous_mode){
 (void)privilege;
 (void)previous_mode;
 return 0;
}

static int32_t MS driver_file_keep_alive1413(const wdm1413_file_object *file,const void *process){
 if(!file||file!=driver_file1413||process!=&driver_process_object1413)
  return (int32_t)0xc000000du;
 /* Engacer has no Windows background-app suspension policy. */
 return (int32_t)0xc00000bbu;
}

static uint8_t MS driver_debugger_not_present1413(void){
 /* The private WDM runtime has no Windows kernel debugger transport. */
 return 1;
}

static int32_t MS driver_find_message1413(uint64_t,unsigned,unsigned,unsigned,const void **);

static uint32_t MS driver_active_console1413(void){
 int64_t session=(int64_t)sys8(W8_SYS_PROCESSES148,0,W8_PROCESS_ACTIVE_CONSOLE1413,0,0,0);
 return session<0?UINT32_MAX:(uint32_t)session;
}

static int32_t MS driver_requestor_session1413(const wdm1413_irp *request,uint32_t *session){
 if(!session||driver_execution_level1413()>1||
    sys8(W8_SYS_ACCESS,(uintptr_t)session,sizeof(*session),2,0,0))return (int32_t)0xc000000du;
 *session=UINT32_MAX;
 unsigned pid=driver_origin_pid1413(request);
 uint32_t value=UINT32_MAX;
 if(!pid||sys8(W8_SYS_PROCESSES148,pid,7,(uintptr_t)&value,0,0))return (int32_t)0xc0000001u;
 *session=value;
 return 0;
}

static NORETURN void MS driver_bugcheck1413(uint32_t code,uintptr_t first,uintptr_t second,
                                          uintptr_t third,uintptr_t fourth){
 (void)first;(void)second;(void)third;(void)fourth;
 print8("Private WDM driver bug check code=");
 number8(code);
 print8("\n");
 exit8(0xc0000409u);
}

static __attribute__((used,noinline)) uint32_t MS driver_probe_access1413(const void *buffer,
 size_t length,uint32_t alignment,unsigned permissions){
 if(!length)return 0;
 if(!alignment||(alignment&(alignment-1)))return 0xc000000du;
 if((uintptr_t)buffer&(alignment-1))return 0x80000002u;
 if(driver_execution_level1413()>1)return 0xc000000du;
 return sys8(W8_SYS_ACCESS,(uintptr_t)buffer,length,permissions,0,0)?0xc0000005u:0;
}

/* Raise from the PE caller's stack so its C handler can catch a bad probe. */
__attribute__((naked)) static void MS driver_probe_read1413(const void *buffer,size_t length,uint32_t alignment){
 __asm__ volatile("mov $1, %r9d; jmp driver_probe_dispatch1413");
}

__attribute__((naked)) static void MS driver_probe_write1413(const void *buffer,size_t length,uint32_t alignment){
 __asm__ volatile("mov $2, %r9d; jmp driver_probe_dispatch1413");
}

__attribute__((used,naked)) static void MS driver_probe_dispatch1413(void){
 __asm__ volatile("sub $40, %rsp; call driver_probe_access1413; add $40, %rsp;"
                  "test %eax, %eax; jz 1f; mov %eax, %ecx; mov $1, %edx;"
                  "xor %r8d, %r8d; xor %r9d, %r9d; jmp f_RaiseException; 1: ret");
}

static unsigned driver_list_address1413(const wdm1413_list_entry *entry){
 return entry&&!((uintptr_t)entry&7u);
}

static wdm1413_list_entry *driver_list_insert1413(wdm1413_list_entry *head,
 wdm1413_list_entry *entry,uint64_t *lock,unsigned tail){
 if(!driver_list_address1413(head)||!driver_list_address1413(entry)||entry==head)
  fail8("Invalid private interlocked list entry.");
 uint8_t previous=driver_spin_acquire1413(lock);
 wdm1413_list_entry *neighbor=tail?head->previous:head->next;
 if(!driver_list_address1413(neighbor)||neighbor==entry||
    (tail?neighbor->next:neighbor->previous)!=head){
  driver_spin_release1413(lock,previous);
  fail8("Inconsistent private interlocked list links.");
 }
 wdm1413_list_entry *left=tail?neighbor:head,*right=tail?head:neighbor;
 entry->previous=left;
 entry->next=right;
 left->next=entry;
 right->previous=entry;
 driver_spin_release1413(lock,previous);
 return neighbor==head?0:neighbor;
}

static wdm1413_list_entry *MS driver_list_insert_head1413(wdm1413_list_entry *head,
 wdm1413_list_entry *entry,uint64_t *lock){
 return driver_list_insert1413(head,entry,lock,0);
}

static wdm1413_list_entry *MS driver_list_insert_tail1413(wdm1413_list_entry *head,
 wdm1413_list_entry *entry,uint64_t *lock){
 return driver_list_insert1413(head,entry,lock,1);
}

static wdm1413_list_entry *MS driver_list_remove_head1413(wdm1413_list_entry *head,uint64_t *lock){
 if(!driver_list_address1413(head))fail8("Invalid private interlocked list head.");
 uint8_t previous=driver_spin_acquire1413(lock);
 wdm1413_list_entry *first=head->next;
 if(!driver_list_address1413(first)||first->previous!=head||
    !driver_list_address1413(first->next)||first->next->previous!=first||
    (first!=head&&first->next==first)){
  driver_spin_release1413(lock,previous);
  fail8("Inconsistent private interlocked list links.");
 }
 if(first!=head){
  head->next=first->next;
  first->next->previous=head;
 }
 driver_spin_release1413(lock,previous);
 return first==head?0:first;
}

static int driver_compare_wide1413(const uint16_t *left,const uint16_t *right,size_t count,
                                   unsigned ignore_case){
 for(size_t i=0;i<count;++i){
  unsigned a=left[i],b=right[i];
  if(ignore_case){
   if(a>='A'&&a<='Z')a+='a'-'A';
   if(b>='A'&&b<='Z')b+='a'-'A';
  }
  if(a!=b||!a)return (int)a-(int)b;
 }
 return 0;
}

static int MS driver_wcsnicmp1413(const uint16_t *left,const uint16_t *right,size_t count){
 return driver_compare_wide1413(left,right,count,1);
}

static int MS driver_wcsncmp1413(const uint16_t *left,const uint16_t *right,size_t count){
 return driver_compare_wide1413(left,right,count,0);
}

static uint32_t MS driver_random_ex1413(uint32_t *seed){
 if(!seed||sys8(W8_SYS_ACCESS,(uintptr_t)seed,sizeof(*seed),3,0,0))
  fail8("Invalid private RtlRandomEx seed buffer.");
 /* Legacy seed recurrence, with a 64-bit intermediate for all ULONG seeds. */
 uint32_t next=(uint32_t)(((uint64_t)*seed*0x7fffffedu+0x7fffffc3u)%0x7fffffffu);
 *seed=next;
 return next;
}

/* A pure-virtual dispatch is a driver failure; never report it as success. */
static int32_t MS driver_pure_call1413(void){
 fail8("Original kernel driver invoked a pure virtual function.");
}
static uintptr_t MS driver_bits_set1413(uintptr_t value){
 value-= (value>>1)&(uintptr_t)0x5555555555555555ull;
 value=(value&(uintptr_t)0x3333333333333333ull)+((value>>2)&(uintptr_t)0x3333333333333333ull);
 value=(value+(value>>4))&(uintptr_t)0x0f0f0f0f0f0f0f0full;
 value*= (uintptr_t)0x0101010101010101ull;
 return value>>(sizeof(uintptr_t)*8-8);
}

/* The caller holds driver_device_lock1413. Only this driver's live devices are admitted. */
static unsigned *driver_object_refs1413(const void *object){
 if(!object)return 0;
 if(object==driver_device1413)return &driver_device_refs1413;
 if(object==driver_usb_pdo1413)return &driver_usb_pdo_refs1413;
 for(unsigned i=0;i<8;i++)
  if(object==driver_children1413[i])return &driver_child_refs1413[i];
 return 0;
}

static unsigned driver_child_slot1413(const wdm1413_device_object *device){
 if(device)for(unsigned i=0;i<8;i++)if(device==driver_children1413[i])return i;
 return 8;
}

static wdm1413_device_object *driver_stack_upper1413(const wdm1413_device_object *target){
 if(target&&target==driver_usb_pdo1413)return driver_device1413;
 for(unsigned i=0;i<8;i++)
  if(target&&driver_child_lower1413[i]==target)return driver_children1413[i];
 return 0;
}

static wdm1413_device_object *driver_stack_top1413(wdm1413_device_object *object){
 if(!driver_object_refs1413(object))return 0;
 for(unsigned i=0;i<=9;i++){
  wdm1413_device_object *upper=driver_stack_upper1413(object);
  if(!upper)return object;
  object=upper;
 }
 return 0;
}

static wdm1413_device_object *MS driver_get_attached_device1413(wdm1413_device_object *object){
 lock_enter142(&driver_device_lock1413);
 wdm1413_device_object *top=driver_stack_top1413(object);
 unsigned *refs=driver_object_refs1413(top);
 unsigned admitted=refs&&*refs<UINT32_MAX&&!driver_device_closing1413;
 if(admitted)++*refs;
 lock_leave142(&driver_device_lock1413);
 if(!admitted)fail8("Invalid private WDM device reference.");
 return top;
}

static wdm1413_device_object *MS driver_get_lower_device1413(wdm1413_device_object *object){
 lock_enter142(&driver_device_lock1413);
 unsigned slot=driver_child_slot1413(object);
 wdm1413_device_object *lower=slot<8?driver_child_lower1413[slot]:
                              object==driver_device1413?driver_usb_pdo1413:0;
 unsigned *refs=driver_object_refs1413(lower);
 unsigned admitted=driver_object_refs1413(object)&&(!refs||*refs<UINT32_MAX)&&!driver_device_closing1413;
 if(admitted&&refs)++*refs;
 lock_leave142(&driver_device_lock1413);
 if(!admitted)fail8("Invalid private WDM device stack query.");
 return lower;
}

static wdm1413_device_object *MS driver_attach_device1413(wdm1413_device_object *source,
                                                         wdm1413_device_object *target){
 if(driver_execution_level1413()>1)return 0;
 lock_enter142(&driver_device_lock1413);
 unsigned slot=driver_child_slot1413(source);
 wdm1413_device_object *top=driver_stack_top1413(target);
 if(slot==8||!top||source==top||driver_child_lower1413[slot]||
    driver_stack_upper1413(source)||driver_device_closing1413||
    top->stack_size<1||top->stack_size>=10)top=0;
 if(top){
  driver_child_lower1413[slot]=top;
  top->attached_device=(uintptr_t)source;
  source->stack_size=top->stack_size+1;
  source->alignment_requirement=top->alignment_requirement;
 }
 lock_leave142(&driver_device_lock1413);
 return top;
}

static void MS driver_detach_device1413(wdm1413_device_object *lower){
 if(driver_execution_level1413())fail8("Invalid private WDM device detachment level.");
 lock_enter142(&driver_device_lock1413);
 wdm1413_device_object *source=driver_stack_upper1413(lower);
 unsigned slot=driver_child_slot1413(source);
 unsigned admitted=slot<8&&!driver_stack_upper1413(source);
 if(admitted){
  driver_child_lower1413[slot]=0;
  lower->attached_device=0;
  source->stack_size=1;
  source->alignment_requirement=0;
 }
 lock_leave142(&driver_device_lock1413);
 if(!admitted)fail8("Invalid private WDM device detachment.");
}

static intptr_t MS driver_reference_device1413(const void *object){
 lock_enter142(&driver_device_lock1413);
 unsigned *refs=driver_object_refs1413(object);
 unsigned admitted=refs&&*refs<UINT32_MAX&&!driver_device_closing1413;
 if(admitted)++*refs;
 lock_leave142(&driver_device_lock1413);
 if(!admitted)fail8("Invalid private WDM object reference.");
 return 0; /* The WDM return register is reserved. */
}

static intptr_t MS driver_dereference_device1413(const void *object){
 lock_enter142(&driver_device_lock1413);
 unsigned *refs=driver_object_refs1413(object);
 unsigned admitted=refs&&*refs;
 if(admitted)--*refs;
 lock_leave142(&driver_device_lock1413);
 if(!admitted)fail8("Unbalanced private WDM device reference.");
 return 0;
}

static void device_hex1413(uint16_t *text,uint16_t value){
 static const char digits[]="0123456789ABCDEF";
 for(unsigned i=0;i<4;++i)text[i]=(uint16_t)digits[(value>>(12-4*i))&15u];
}

static int32_t driver_usb_hardware_ids1413(wdm1413_device_object *pdo,
 uint32_t size,void *data,uint32_t *required){
 const int32_t invalid=(int32_t)0xc000000du;
 lock_enter142(&driver_device_lock1413);
 uint64_t session=pdo&&pdo==driver_usb_pdo1413&&!driver_device_closing1413?
                  driver_usb_session1413:0;
 lock_leave142(&driver_device_lock1413);
 if(!session)return (int32_t)0xc0000010u;
 w8_usb_interface1413 identity;
 if(sys8(W8_SYS_USB_INTERFACE1413,W8_USB_INTERFACE_QUERY1413,session,
    (uintptr_t)&identity,sizeof(identity),0))return (int32_t)0xc000009du;
 if(identity.interface_count!=1)return (int32_t)0xc0000034u;
 if(size&&!data)return invalid;
 uint16_t ids[]=u"USB\\VID_0000&PID_0000&REV_0000\0USB\\VID_0000&PID_0000\0";
 *required=sizeof(ids);
 if(size<sizeof(ids))return (int32_t)0xc0000023u;
 if(sys8(W8_SYS_ACCESS,(uintptr_t)data,sizeof(ids),2,0,0))return invalid;
 device_hex1413(ids+8,identity.vendor);
 device_hex1413(ids+17,identity.product);
 device_hex1413(ids+26,identity.revision);
 device_hex1413(ids+39,identity.vendor);
 device_hex1413(ids+48,identity.product);
 memcpy(data,ids,sizeof(ids));
 return 0;
}

static int32_t MS driver_get_registry_property1413(wdm1413_device_object *pdo,
 uint32_t property,uint32_t size,void *data,uint32_t *required){
 enum {DevicePropertyHardwareID=1};
 if(property!=DevicePropertyHardwareID)return (int32_t)0xc00000f0u;
 if(!required||driver_execution_level1413()||
    sys8(W8_SYS_ACCESS,(uintptr_t)required,sizeof(*required),2,0,0))
  return (int32_t)0xc000000du;
 return driver_usb_hardware_ids1413(pdo,size,data,required);
}

static void driver_events_close1413(void){
 for(unsigned i=0;i<16;++i)
  if(driver_events1413[i].handle)
   sys8(W8_SYS_SYNC_CLOSE,driver_events1413[i].handle,0,0,0,0);
 memset(driver_events1413,0,sizeof(driver_events1413));
 memset(driver_dpcs1413,0,sizeof(driver_dpcs1413));
 memset(&driver_dpc_worker1413,0,sizeof(driver_dpc_worker1413));
}

/* Driver-private resident pages outside the Win32 VirtualAlloc ranges. */
#define DRIVER_POOL_BASE1413 UINT64_C(0x138000000)
#define DRIVER_POOL_SLOT1413 65536u
static struct {unsigned bytes,tag;size_t requested;} driver_pool1413[16];
static lock142 driver_pool_lock1413;

static uint64_t driver_pool_address1413(unsigned index){
 return DRIVER_POOL_BASE1413+(uint64_t)index*DRIVER_POOL_SLOT1413;
}

static void *MS driver_pool_allocate1413(uint64_t flags,size_t size,uint32_t tag){
 if((uint32_t)flags!=0x40||!size||size>DRIVER_POOL_SLOT1413||!tag)return 0;
 unsigned bytes=(unsigned)(size+4095)&~4095u;
 uint64_t address=0;
 lock_enter142(&driver_pool_lock1413);
 for(unsigned i=0;i<16;++i){
  if(driver_pool1413[i].bytes)continue;
  uint64_t base=driver_pool_address1413(i);
  if(sys8(W8_SYS_MAP,base,bytes,3,0,0))continue;
  driver_pool1413[i].bytes=bytes;
  driver_pool1413[i].tag=tag;
  driver_pool1413[i].requested=size;
  address=base;
  break;
 }
 lock_leave142(&driver_pool_lock1413);
 return (void *)(uintptr_t)address;
}

static void *MS driver_pool_allocate_legacy1413(unsigned type,size_t size,uint32_t tag){
 unsigned pool=type&~256u; /* POOL_COLD_ALLOCATION is advisory. */
 if(pool!=0&&pool!=512)return 0; /* NonPagedPool or NonPagedPoolNx. */
 return driver_pool_allocate1413(0x40,size,tag);
}

extern void MS f_RaiseException(unsigned,unsigned,unsigned,const uint64_t *);

static void *MS driver_pool_allocate_quota1413(unsigned type,size_t size,uint32_t tag){
 /* The native allocator already charges committed pages to this process. */
 void *address=driver_pool_allocate_legacy1413(type&~8u,size,tag);
 if(!address&&!(type&8u))f_RaiseException(0xc000009au,1,0,0);
 return address;
}

static void driver_pool_release1413(unsigned slot){
 if(sys8(W8_SYS_UNMAP,driver_pool_address1413(slot),driver_pool1413[slot].bytes,0,0,0))
  fail8("Private driver pool mapping could not be released.");
 driver_pool1413[slot].bytes=0;
 driver_pool1413[slot].tag=0;
 driver_pool1413[slot].requested=0;
}

static void MS driver_pool_free1413(void *address,uint32_t tag){
 uint64_t offset=(uintptr_t)address-DRIVER_POOL_BASE1413;
 unsigned slot=(unsigned)(offset/DRIVER_POOL_SLOT1413);
 if(offset>=16u*DRIVER_POOL_SLOT1413||(offset%DRIVER_POOL_SLOT1413))
  fail8("Invalid private driver pool address.");
 lock_enter142(&driver_pool_lock1413);
 /* ExFreePool expands to ExFreePoolWithTag(address, 0). A supplied
  * nonzero tag remains an exact check against this driver's allocation. */
 if(!driver_pool1413[slot].bytes||(tag&&driver_pool1413[slot].tag!=tag))
  fail8("Invalid private driver pool tag or lifetime.");
 driver_pool_release1413(slot);
 lock_leave142(&driver_pool_lock1413);
}

static void MS driver_pool_free_untagged1413(void *address){
 driver_pool_free1413(address,0);
}

enum { DRIVER_ERROR_LOG_TAG1413=0x45674f49u,DRIVER_ERROR_LOG_HEADER1413=44u };

static unsigned driver_error_log_size1413(const void *entry){
 uintptr_t offset=(uintptr_t)entry-(uintptr_t)DRIVER_POOL_BASE1413;
 if(!entry||offset>=16u*DRIVER_POOL_SLOT1413||offset%DRIVER_POOL_SLOT1413)return 0;
 unsigned slot=(unsigned)(offset/DRIVER_POOL_SLOT1413);
 lock_enter142(&driver_pool_lock1413);
 unsigned size=driver_pool1413[slot].tag==DRIVER_ERROR_LOG_TAG1413?
               (unsigned)driver_pool1413[slot].requested:0;
 lock_leave142(&driver_pool_lock1413);
 return size;
}

static void *MS driver_error_log_allocate1413(void *io_object,uint8_t size){
 unsigned owned=io_object==driver_log_owner1413||io_object==driver_device1413||io_object==driver_usb_pdo1413;
 lock_enter142(&driver_device_lock1413);
 for(unsigned i=0;i<8&&!owned;++i)owned=io_object==driver_children1413[i];
 lock_leave142(&driver_device_lock1413);
 if(!owned||size<DRIVER_ERROR_LOG_HEADER1413)return 0;
 void *entry=driver_pool_allocate1413(0x40,size,DRIVER_ERROR_LOG_TAG1413);
 if(entry)memset(entry,0,size);
 return entry;
}

static void MS driver_error_log_free1413(void *entry){
 if(!driver_error_log_size1413(entry))fail8("Invalid private driver error-log packet.");
 driver_pool_free1413(entry,DRIVER_ERROR_LOG_TAG1413);
}

static void MS driver_error_log_write1413(void *entry){
 unsigned bytes=driver_error_log_size1413(entry);
 if(bytes<DRIVER_ERROR_LOG_HEADER1413||sys8(W8_SYS_ACCESS,(uintptr_t)entry,bytes,1,0,0))
  fail8("Invalid private driver error-log packet.");
 uint16_t dump=0,strings=0,string_offset=0,category=0;
 int32_t error=0,final=0;
 uint32_t unique=0,sequence=0,control=0;
 memcpy(&dump,(uint8_t *)entry+2,2);
 memcpy(&strings,(uint8_t *)entry+4,2);
 memcpy(&string_offset,(uint8_t *)entry+6,2);
 memcpy(&category,(uint8_t *)entry+8,2);
 memcpy(&error,(uint8_t *)entry+12,4);
 memcpy(&unique,(uint8_t *)entry+16,4);
 memcpy(&final,(uint8_t *)entry+20,4);
 memcpy(&sequence,(uint8_t *)entry+24,4);
 memcpy(&control,(uint8_t *)entry+28,4);
 if((dump&3u)||dump>bytes-40u||(strings&&(string_offset<40u+dump||string_offset>=bytes)))
  fail8("Malformed private driver error-log packet.");
 unsigned cursor=string_offset;
 for(unsigned i=0;i<strings;++i){
  unsigned terminated=0;
  while(cursor+1<bytes){
   uint16_t ch;memcpy(&ch,(uint8_t *)entry+cursor,2);cursor+=2;
   if(!ch){terminated=1;break;}
  }
  if(!terminated)fail8("Malformed private driver error-log insertion string.");
 }
 print8("WDM_IO_ERROR category=");number8(category);
 print8(" code=");number8((uint32_t)error);
 print8(" final=");number8((uint32_t)final);
 print8(" unique=");number8(unique);
 print8(" sequence=");number8(sequence);
 print8(" ioctl=");number8(control);
 print8(" dump=");number8(dump);
 print8(" strings=");number8(strings);
 for(unsigned i=0;i<dump;++i){print8(i?",":" data=");number8(((uint8_t *)entry)[40+i]);}
 print8("\n");
 driver_error_log_free1413(entry);
}

static void driver_pool_close1413(void){
 for(unsigned i=0;i<16;++i)
  if(driver_pool1413[i].bytes)driver_pool_release1413(i);
}

enum { DRIVER_IRP_TAG1413=0x33315249u };

static void driver_irp_initialize1413(wdm1413_irp *request,int8_t stack_count,int32_t status){
 size_t size=sizeof(*request)+(unsigned)stack_count*sizeof(wdm1413_io_stack);
 memset(request,0,size);
 request->type=6;
 request->size=(uint16_t)size;
 request->stack_count=stack_count;
 request->current_location=stack_count+1;
 request->current_stack=(uintptr_t)request+size;
 request->io_status.result.status=status;
 uintptr_t list=(uintptr_t)request->reserved_thread_list;
 request->reserved_thread_list[0]=request->reserved_thread_list[1]=list;
}

static wdm1413_irp *MS driver_irp_allocate1413(int8_t stack_count,uint8_t charge_quota){
 if(stack_count<=0||stack_count==INT8_MAX||charge_quota>1)return 0;
 /* All windows runtime pool pages are charged to the current process. */
 size_t size=sizeof(wdm1413_irp)+(unsigned)stack_count*sizeof(wdm1413_io_stack);
 wdm1413_irp *request=driver_pool_allocate1413(0x40,size,DRIVER_IRP_TAG1413);
 if(request)driver_irp_initialize1413(request,stack_count,0);
 return request;
}

static void MS driver_irp_reuse1413(wdm1413_irp *request,int32_t status){
 uintptr_t offset=(uintptr_t)request-DRIVER_POOL_BASE1413;
 if(offset>=16u*DRIVER_POOL_SLOT1413||offset%DRIVER_POOL_SLOT1413||driver_execution_level1413())
  fail8("Invalid private WDM IRP reuse.");
 lock_enter142(&driver_request_lock1413);
 for(unsigned i=0;i<16;i++)if(driver_power_waits1413[i].request==request)
  fail8("Cannot reuse a submitted private power IRP.");
 lock_enter142(&driver_pool_lock1413);
 unsigned slot=(unsigned)(offset/DRIVER_POOL_SLOT1413);
 if(driver_pool1413[slot].tag!=DRIVER_IRP_TAG1413||request->type!=6||
    request->stack_count<1||request->stack_count==INT8_MAX||
    request->size!=sizeof(*request)+(unsigned)request->stack_count*sizeof(wdm1413_io_stack)||
    request->size>driver_pool1413[slot].bytes||request->mdl_address)
  fail8("Cannot reuse an invalid or attached private IRP.");
 driver_irp_initialize1413(request,request->stack_count,status);
 lock_leave142(&driver_pool_lock1413);
 lock_leave142(&driver_request_lock1413);
}

static void MS driver_irp_free1413(wdm1413_irp *request){
 driver_pool_free1413(request,DRIVER_IRP_TAG1413);
}

static unsigned driver_irp_has_stack1413(const wdm1413_irp *request){
 if(!request||sys8(W8_SYS_ACCESS,(uintptr_t)request,sizeof(*request),3,0,0)||
    request->type!=6||request->stack_count<1||request->current_location<2||
    request->current_location>request->stack_count+1)return 0;
 lock_enter142(&driver_request_lock1413);
 unsigned primary=request==driver_request1413&&!driver_completed1413;
 lock_leave142(&driver_request_lock1413);
 if(primary)return request->stack_count==2&&request->current_location==2;
 uintptr_t offset=(uintptr_t)request-DRIVER_POOL_BASE1413;
 if(offset>=16u*DRIVER_POOL_SLOT1413||offset%DRIVER_POOL_SLOT1413)return 0;
 unsigned slot=(unsigned)(offset/DRIVER_POOL_SLOT1413);
 size_t size=sizeof(*request)+(unsigned)request->stack_count*sizeof(wdm1413_io_stack);
 lock_enter142(&driver_pool_lock1413);
 unsigned valid=driver_pool1413[slot].tag==DRIVER_IRP_TAG1413&&size<=driver_pool1413[slot].bytes&&
    request->size==size&&request->current_stack==(uintptr_t)(request+1)+
      (unsigned)(request->current_location-1)*sizeof(wdm1413_io_stack);
 lock_leave142(&driver_pool_lock1413);
 return valid;
}

static uint8_t MS driver_irp_cancel1413(wdm1413_irp *request){
 if(driver_execution_level1413()||!driver_irp_has_stack1413(request))return 0;
 lock_enter142(&driver_cancel_call_lock1413);
 uint8_t level;
 driver_cancel_acquire1413(&level);
 lock_enter142(&driver_request_lock1413);
 unsigned active=request!=driver_request1413||!driver_completed1413;
 uintptr_t callback=active?driver_cancel_mark1413(request,level):0;
 lock_leave142(&driver_request_lock1413);
 wdm1413_device_object *device=0;
 if(callback&&request->current_location<=request->stack_count){
  const wdm1413_io_stack *stack=(const void *)(uintptr_t)request->current_stack;
  if(!sys8(W8_SYS_ACCESS,(uintptr_t)stack,sizeof(*stack),1,0,0)){
   lock_enter142(&driver_device_lock1413);
   void *object=(void *)(uintptr_t)stack->device_object;
   if(driver_object_refs1413(object))device=object;
   lock_leave142(&driver_device_lock1413);
  }
 }
 unsigned called=driver_cancel_invoke1413(feature_module1413,callback,device,request);
 if(__atomic_load_n(&driver_cancel_lock1413.owner,__ATOMIC_RELAXED)==tid142())
  driver_cancel_release1413(level);
 lock_leave142(&driver_cancel_call_lock1413);
 return (uint8_t)called;
}

static int32_t driver_usb_query_id1413(wdm1413_device_object *pdo,unsigned kind,uint64_t *information){
 if(kind>1)return (int32_t)0xc00000bbu;
 uint16_t ids[64];
 uint32_t bytes=0;
 int32_t status=driver_usb_hardware_ids1413(pdo,sizeof(ids),ids,&bytes);
 if(status)return status;
 const uint16_t *start=ids;
 if(!kind){
  /* The less-specific second hardware ID is the USB device ID. */
  while(*start++){}
  bytes-=(uint32_t)((start-ids)*sizeof(*ids)+sizeof(*ids));
 }
 void *copy=driver_pool_allocate1413(0x40,bytes,0x33314449u);
 if(!copy)return (int32_t)0xc000009au;
 memcpy(copy,start,bytes);
 *information=(uintptr_t)copy;
 return 0;
}

/* A terminal USB device power request is complete only after the
 * owned native interface has changed link state. */
static int32_t driver_usb_set_power1413(const wdm1413_io_stack *stack){
 unsigned state=stack->parameters.power.state;
 if(stack->parameters.power.type!=1||(state!=1&&state!=4))
  return (int32_t)0xc00000bbu;
 unsigned operation=state==1?W8_USB_INTERFACE_RESUME1413:W8_USB_INTERFACE_SUSPEND1413;
 int64_t status=(int64_t)sys8(W8_SYS_USB_INTERFACE1413,operation,driver_usb_session1413,0,0,0);
 switch(status){
 case 0:return 0;
 case -5:return (int32_t)0xc0000022u;
 case -6:return (int32_t)0xc000009du;
 case -50:return (int32_t)0xc00000bbu;
 case -121:return (int32_t)0xc00000b5u;
 default:return (int32_t)0xc0000185u;
 }
}

static int32_t MS driver_call_lower1413(wdm1413_device_object *pdo,wdm1413_irp *request){
 const int32_t invalid=(int32_t)0xc000000du,unsupported=(int32_t)0xc00000bbu;
 if(!pdo||pdo!=driver_usb_pdo1413||driver_execution_level1413()||
    !driver_irp_has_stack1413(request))return invalid;
 const uint64_t current=request->current_stack;
 if(current<sizeof(wdm1413_io_stack))return invalid;
 wdm1413_io_stack *lower=(wdm1413_io_stack *)(uintptr_t)(current-sizeof(*lower));
 if(sys8(W8_SYS_ACCESS,(uintptr_t)lower,sizeof(*lower),3,0,0)||
    (lower->completion_routine&&!driver_callback1413(feature_module1413,lower->completion_routine)))
  return invalid;
 unsigned control=lower->control;
 uintptr_t completion=lower->completion_routine,context=lower->context;
 lower->device_object=(uintptr_t)pdo;
 --request->current_location;
 request->current_stack=(uintptr_t)lower;
 request->io_status.information=0;
 int32_t status=unsupported;
 if(request->cancel)status=(int32_t)0xc0000120u;
 else if(lower->major_function==27&&lower->minor_function==0x13)
  status=driver_usb_query_id1413(pdo,(unsigned)lower->parameters.reserved_parameters[0],
                                &request->io_status.information);
 else if(lower->major_function==0x16&&lower->minor_function==2)
  status=driver_usb_set_power1413(lower);
 request->io_status.result.status=status;
 ++request->current_location;
 request->current_stack=current;
 if(completion&&((request->cancel&&(control&0x20))||
    (status>=0&&(control&0x40))||(status<0&&(control&0x80)))){
  int32_t result=((int32_t(MS*)(wdm1413_device_object *,wdm1413_irp *,void *))completion)
     (request->current_location<=request->stack_count?driver_device1413:0,request,(void *)context);
  if(result==(int32_t)0xc0000016u)return status;
 }
 driver_complete1413(request,0);
 return status;
}

/* IoSetCompletionRoutineEx stores a driver-owned callback in the next lower
 * stack slot. The current IofCallDriver path is synchronous, so the active
 * module remains pinned until that callback returns. */
static int32_t MS driver_set_completion_ex1413(wdm1413_device_object *device,
 wdm1413_irp *request,uintptr_t callback,void *context,uint8_t success,uint8_t error,uint8_t cancel){
 const int32_t invalid=(int32_t)0xc000000du;
 if(!device||device!=driver_device1413||!request||!callback||success>1||error>1||cancel>1||
    (!success&&!error&&!cancel)||!driver_irp_has_stack1413(request)||
    !driver_callback1413(feature_module1413,callback))return invalid;
 uintptr_t current=request->current_stack;
 if(current<sizeof(wdm1413_io_stack))return invalid;
 wdm1413_io_stack *lower=(wdm1413_io_stack *)(current-sizeof(*lower));
 if(sys8(W8_SYS_ACCESS,(uintptr_t)lower,sizeof(*lower),3,0,0))return invalid;
 lower->completion_routine=callback;
 lower->context=(uintptr_t)context;
 lower->control=(lower->control&~0xe0u)|(cancel?0x20u:0)|(success?0x40u:0)|(error?0x80u:0);
 return 0;
}

/* Windows Vista and later route power IRPs through the ordinary I/O manager.
 * This target models only its synchronous, USB-backed lower stack. */
static int32_t MS driver_power_call1413(wdm1413_device_object *device,wdm1413_irp *request){
 if(!request||!driver_irp_has_stack1413(request))return (int32_t)0xc000000du;
 const wdm1413_io_stack *stack=(const void *)(uintptr_t)request->current_stack;
 if(sys8(W8_SYS_ACCESS,(uintptr_t)stack,sizeof(*stack),1,0,0)||stack->major_function!=0x16)
  return (int32_t)0xc000000du;
 return driver_call_lower1413(device,request);
}

#include "wdm-interface1413.inc"
#include "version-profile148.h"

static int32_t MS driver_version1413(void *data){
 const int32_t invalid=(int32_t)0xc000000du;
 const unsigned base_size=276,extended_size=284;
 if(driver_execution_level1413()||!interface_access1413(data,sizeof(uint32_t),1))return invalid;
 const unsigned bytes=*(const uint32_t*)data;
 if((bytes!=base_size&&bytes!=extended_size)||!interface_access1413(data,bytes,2))return invalid;
 version_profile148(data,bytes,extended_size);
 return 0;
}

#include "wdm-feature1413.inc"
#include "wdm-feature-config1413.inc"
#include "wdm-wmi1413.inc"
#include "wdm-mdl1413.inc"
#include "wdm-debug1413.inc"
#include "wdf1413.inc"
#include "wdm-registry1413.inc"

/* Private unnamed WDM devices are owned by the active driver. Naming and
 * exposure of child devices require a PnP instance, outside this allocator. */
#define DRIVER_DEVICE_TAG1413 0x76654445u
static unsigned driver_bus_refresh1413,driver_bus_children1413;

static void MS driver_invalidate_relations1413(wdm1413_device_object *device,unsigned relation){
 lock_enter142(&driver_device_lock1413);
 if(relation||!device||device!=driver_usb_pdo1413||driver_device_closing1413)
  fail8("Unsupported private WDM device relations source.");
 driver_bus_refresh1413=1;
 lock_leave142(&driver_device_lock1413);
}

static void driver_refresh_relations1413(void){
 if(!driver_bus_refresh1413)return;
 driver_bus_refresh1413=0;
 wdm1413_driver_object *driver=wdf1413.driver;
 uintptr_t dispatch=driver->major_function[27];
 if(!driver_callback1413(feature_module1413,dispatch)||!driver_device1413)
  fail8("Private WDM bus has no PnP dispatch.");
 wdm1413_io_stack stacks[2]={0};
 stacks[1]=(wdm1413_io_stack){.major_function=27,.minor_function=7,
                             .device_object=(uintptr_t)driver_device1413};
 wdm1413_irp request={.type=6,.size=sizeof(request),.stack_count=2,.current_location=2,
  .current_stack=(uintptr_t)&stacks[1],.io_status.result.status=(int32_t)0xc00000bbu};
 lock_enter142(&driver_request_lock1413);
 if(driver_request1413)fail8("Private WDM relation query overlaps another dispatch.");
 driver_request1413=&request;
 driver_completed1413=0;
 lock_leave142(&driver_request_lock1413);
 int32_t status=((int32_t(MS*)(wdm1413_device_object *,wdm1413_irp *))dispatch)(driver_device1413,&request);
 lock_enter142(&driver_request_lock1413);
 unsigned completions=driver_completed1413;
 driver_request1413=0;
 lock_leave142(&driver_request_lock1413);
 if(status||completions!=1||stacks[1].control&1||request.io_status.result.status)
  fail8("Private WDM bus relations query did not complete successfully.");
 struct {uint32_t count,padding;uintptr_t objects[8];} *relations=(void *)request.io_status.information;
 uintptr_t offset=(uintptr_t)relations-DRIVER_POOL_BASE1413;
 if(offset>=16u*DRIVER_POOL_SLOT1413||offset%DRIVER_POOL_SLOT1413)
  fail8("Private WDM bus relations buffer is outside its pool.");
 lock_enter142(&driver_pool_lock1413);
 unsigned bytes=driver_pool1413[offset/DRIVER_POOL_SLOT1413].bytes;
 if(bytes<8||relations->count>8||bytes<8+relations->count*sizeof(uintptr_t))
  fail8("Invalid private WDM bus relations length.");
 unsigned children=0;
 for(unsigned i=0;i<relations->count;i++){
  unsigned slot=0;
  while(slot<8&&(!driver_children1413[slot]||(uintptr_t)driver_children1413[slot]!=relations->objects[i]))++slot;
  if(slot==8||(children&(1u<<slot)))fail8("Invalid private WDM bus child.");
  children|=1u<<slot;
 }
 driver_bus_children1413=children;
 lock_leave142(&driver_pool_lock1413);
 driver_pool_free1413(relations,0);
}


static int32_t MS driver_create_device1413(wdm1413_driver_object *driver,uint32_t extension,
 const wdm1413_unicode_string *name,uint32_t type,uint32_t characteristics,uint8_t exclusive,
 wdm1413_device_object **result){
 const int32_t invalid=(int32_t)0xc000000du,resources=(int32_t)0xc000009au;
 if(!interface_access1413(result,sizeof(*result),2))return invalid;
 *result=0;
 if(!driver||driver!=wdf1413.driver||driver_execution_level1413()>1||exclusive>1||
    extension>DRIVER_POOL_SLOT1413-sizeof(wdm1413_device_object))return invalid;
 if(name)return (int32_t)0xc00000bbu;
 lock_enter142(&driver_device_lock1413);
 unsigned slot=0;
 while(slot<8&&driver_children1413[slot])++slot;
 int32_t status=resources;
 if(slot<8&&!driver_device_closing1413){
  size_t bytes=sizeof(wdm1413_device_object)+extension;
  wdm1413_device_object *device=driver_pool_allocate1413(0x40,bytes,DRIVER_DEVICE_TAG1413);
  if(device){
   memset(device,0,bytes);
   device->type=3;
   device->size=sizeof(*device);
   device->driver_object=(uintptr_t)driver;
   device->device_extension=extension?(uintptr_t)(device+1):0;
   device->device_type=type;
   device->characteristics=characteristics;
   device->flags=0x80u|(exclusive?8u:0u);
   device->stack_size=1;
   device->next_device=driver->device_object;
   driver->device_object=(uintptr_t)device;
   driver_children1413[slot]=device;
   driver_child_power1413[slot]=0;
   *result=device;
   status=0;
  }
 }
 lock_leave142(&driver_device_lock1413);
 return status;
}

static void MS driver_delete_device1413(wdm1413_device_object *device){
 lock_enter142(&driver_device_lock1413);
 unsigned slot=0;
 while(slot<8&&driver_children1413[slot]!=device)++slot;
 if(!device||slot==8||driver_stack_upper1413(device)||driver_child_lower1413[slot]||
    device->reference_count||driver_child_refs1413[slot]||!wdf1413.driver)
  fail8("Invalid private WDM device deletion.");
 uintptr_t *link=&wdf1413.driver->device_object;
 for(unsigned i=0;*link!=(uintptr_t)device;i++){
  wdm1413_device_object *current=(void *)*link;
  unsigned known=0;
  for(unsigned j=0;j<8;j++)known|=current&&current==driver_children1413[j];
  if(i==8||!known)fail8("Inconsistent private WDM driver device list.");
  link=&current->next_device;
 }
 *link=device->next_device;
 driver_children1413[slot]=0;
 driver_bus_children1413&=~(1u<<slot);
 driver_pool_free1413(device,DRIVER_DEVICE_TAG1413);
 lock_leave142(&driver_device_lock1413);
}

/* The current driver owns its client-keyed extensions until unload. */
#define DRIVER_EXTENSION_TAG1413 0x43747845u
static struct {const void *key;void *data;} driver_extensions1413[8];
static lock142 driver_extensions_lock1413;

static int32_t MS driver_extension_allocate1413(wdm1413_driver_object *driver,const void *key,
                                                uint32_t size,void **result){
 const int32_t invalid=(int32_t)0xc000000du,resources=(int32_t)0xc000009au;
 if(!driver||driver!=wdf1413.driver||!key||!size||size>DRIVER_POOL_SLOT1413||
    driver_execution_level1413()>1||!interface_access1413(result,sizeof(*result),2))return invalid;
 *result=0;
 lock_enter142(&driver_extensions_lock1413);
 unsigned available=8;
 int32_t status=resources;
 for(unsigned i=0;i<8;i++){
  if(driver_extensions1413[i].key==key){
   status=(int32_t)0xc0000035u;
   goto done;
  }
  if(!driver_extensions1413[i].key&&available==8)available=i;
 }
 if(available<8){
  void *data=driver_pool_allocate1413(0x40,size,DRIVER_EXTENSION_TAG1413);
  if(data){
   memset(data,0,size);
   driver_extensions1413[available].key=key;
   driver_extensions1413[available].data=data;
   *result=data;
   status=0;
  }
 }
 done:
 lock_leave142(&driver_extensions_lock1413);
 return status;
}

static void *MS driver_extension_get1413(wdm1413_driver_object *driver,const void *key){
 if(!driver||driver!=wdf1413.driver||!key)return 0;
 lock_enter142(&driver_extensions_lock1413);
 void *data=0;
 for(unsigned i=0;i<8;i++)if(driver_extensions1413[i].key==key){
  data=driver_extensions1413[i].data;
  break;
 }
 lock_leave142(&driver_extensions_lock1413);
 return data;
}

#include "wpp1413.inc"

static void MS driver_query_system_time_precise1413(uint64_t *result){
 if(!result||sys8(W8_SYS_ACCESS,(uintptr_t)result,sizeof(*result),2,0,0))
  fail8("Invalid private driver system time output.");
 uint64_t now=sys8(W8_SYS_TIME,1,0,0,0,0);
 if(!now)fail8("The native UTC clock is unavailable.");
 *result=now;
}

static int64_t MS driver_performance_counter1413(int64_t *frequency){
 int64_t counter=(int64_t)sys8(W8_SYS_TIME,2,(uintptr_t)frequency,0,0,0);
 if(counter<0)fail8("Invalid driver performance counter output.");
 return counter;
}
static int32_t driver_drips_flags1413(const wdm1413_device_object *pdo,uint32_t flags,unsigned clear){
 const int32_t invalid=(int32_t)0xc000000du;
 if(driver_execution_level1413()||(flags&~63u))return invalid;
 lock_enter142(&driver_device_lock1413);
 uint64_t session=pdo&&pdo==driver_usb_pdo1413&&!driver_device_closing1413?driver_usb_session1413:0;
 lock_leave142(&driver_device_lock1413);
 if(!session)return invalid;
 int64_t status=(int64_t)sys8(W8_SYS_USB_INTERFACE1413,W8_USB_INTERFACE_DRIPS_FLAGS1413,session,flags,clear,0);
 switch(status){
 case 0:return 0;
 case -5:return (int32_t)0xc0000022u;
 case -6:return (int32_t)0xc000009du;
 case -50:return (int32_t)0xc00000bbu;
 default:return invalid;
 }
}

static int32_t MS driver_drips_set1413(const wdm1413_device_object *pdo,uint32_t flags){
 return driver_drips_flags1413(pdo,flags,0);
}
static int32_t MS driver_drips_clear1413(const wdm1413_device_object *pdo,uint32_t flags){
 return driver_drips_flags1413(pdo,flags,1);
}

#include "wdm-power1413.inc"

typedef void (MS *driver_power_completion1413)(wdm1413_device_object *,uint8_t,
                                               uint32_t,void *,wdm1413_io_status *);

static int32_t MS driver_request_power_irp1413(wdm1413_device_object *device,uint8_t minor,
 uint32_t state,driver_power_completion1413 completion,void *context,wdm1413_irp **output){
 if(minor!=0&&minor!=2&&minor!=3)return (int32_t)0xc00000f0u;
 if(!device||driver_execution_level1413()||
    (completion&&!driver_callback1413(feature_module1413,(uintptr_t)completion)))
  return (int32_t)0xc000000du;
 if(minor!=2||output||(state!=1&&state!=4))return (int32_t)0xc00000bbu;

 lock_enter142(&driver_device_lock1413);
 wdm1413_device_object *top=driver_stack_top1413(device);
 uintptr_t dispatch=top==driver_device1413&&wdf1413.driver?
                    wdf1413.driver->major_function[0x16]:0;
 unsigned supported=(device==driver_usb_pdo1413||device==driver_device1413)&&
                    driver_usb_pdo1413&&top==driver_device1413&&!driver_device_closing1413&&
                    (!dispatch||driver_callback1413(feature_module1413,dispatch));
 wdm1413_device_object *pdo=driver_usb_pdo1413;
 if(supported){
  ++driver_usb_pdo_refs1413;
  ++driver_device_refs1413;
 }
 lock_leave142(&driver_device_lock1413);
 if(!supported)return (int32_t)0xc00000bbu;

 wdm1413_irp *request=driver_irp_allocate1413(dispatch?2:1,0);
 w8_sync_result142 event={0};
 driver_power_wait1413 *wait=0;
 if(request&&dispatch){
  w8_sync_request142 create={.kind=1,.maximum=1};
  if(!sys8(W8_SYS_SYNC_CREATE,(uintptr_t)&create,(uintptr_t)&event,0,0,0)){
   lock_enter142(&driver_request_lock1413);
   for(unsigned i=0;i<16;i++)if(!driver_power_waits1413[i].request){
    wait=&driver_power_waits1413[i];
    *wait=(driver_power_wait1413){.request=request,.event=event.handle};
    break;
   }
   lock_leave142(&driver_request_lock1413);
  }
  if(!wait){
   if(event.handle)sys8(W8_SYS_SYNC_CLOSE,event.handle,0,0,0,0);
   driver_irp_free1413(request);
   request=0;
  }
 }
 if(request){
  wdm1413_io_stack *stack=(wdm1413_io_stack *)(uintptr_t)request->current_stack-1;
  *stack=(wdm1413_io_stack){.major_function=0x16,.minor_function=minor,
                           .device_object=(uintptr_t)(dispatch?top:pdo)};
  stack->parameters.power.type=1;
  stack->parameters.power.state=state;
  if(dispatch){
   --request->current_location;
   request->current_stack=(uintptr_t)stack;
   request->io_status.result.status=(int32_t)0xc00000bbu;
   int32_t result=((int32_t(MS*)(wdm1413_device_object *,wdm1413_irp *))dispatch)(top,request);
   if(result==0x103){
    w8_wait_request142 pending={.handles={event.handle},.count=1,.timeout=UINT32_MAX};
    if(sys8(W8_SYS_WAIT_OBJECTS,(uintptr_t)&pending,0,0,0,0))
     fail8("Private driver power completion wait failed.");
   }
   lock_enter142(&driver_request_lock1413);
   unsigned completed=wait->completed;
   *wait=(driver_power_wait1413){0};
   lock_leave142(&driver_request_lock1413);
   if(sys8(W8_SYS_SYNC_CLOSE,event.handle,0,0,0,0))
    fail8("Private driver power completion event could not be closed.");
   if(completed!=1)request->io_status.result.status=
      result<0?result:(int32_t)0xc0000185u;
  }else driver_call_lower1413(pdo,request);
  if(completion)completion(device,minor,state,context,&request->io_status);
  driver_irp_free1413(request);
 }
 lock_enter142(&driver_device_lock1413);
 --driver_device_refs1413;
 --driver_usb_pdo_refs1413;
 lock_leave142(&driver_device_lock1413);
 return request?0x103:(int32_t)0xc000009au;
}

#include "wdm-pofx1413.inc"

static int32_t MS driver_query_system1413(unsigned,void *,uint32_t,uint32_t *);

static uint32_t MS driver_query_time_increment1413(void){
 return W8_CLOCK_QUANTUM_MS*10000u;
}

/* This restricted driver host has no live kernel dump provider. */
static int32_t MS driver_live_dump_unavailable1413(void){
 return wdf_unsupported1413;
}


static int32_t MS driver_query_path1413(wdm1413_driver_object *driver,wdm1413_unicode_string *result){
 if(driver_execution_level1413()>1||!interface_access1413(result,sizeof(*result),2))
  return wdf_invalid1413;
 *result=(wdm1413_unicode_string){0};
 if(!driver||driver!=wdf1413.driver)return (int32_t)0xc0000022u;
 const module141 *module=feature_module1413;
 if(!module||!module->state||!module->path[0])return (int32_t)0xc0000225u;
 WCHAR path[256];
 int units=utf8_to16(module->path,path,sizeof(path)/sizeof(*path));
 if(units<=0||units>=256)return (int32_t)0xc000003eu;
 for(int i=0;i<units;i++)if(path[i]=='/')path[i]='\\';
 uint16_t length=(uint16_t)(units*sizeof(WCHAR)),capacity=length+sizeof(WCHAR);
 void *copy=driver_pool_allocate1413(0x40,capacity,IF1413_STRING_TAG);
 if(!copy)return (int32_t)0xc000009au;
 memcpy(copy,path,length);
 ((WCHAR *)copy)[units]=0;
 *result=(wdm1413_unicode_string){.length=length,.maximum_length=capacity,.buffer=(uintptr_t)copy};
 return 0;
}

extern int MS f_WideCharToMultiByte(unsigned,unsigned,const WCHAR *,int,char *,int,const char *,int *);

static void MS driver_ansi_init1413(wdm1413_unicode_string *string,const char *text){
 if(!interface_access1413(string,sizeof(*string),2))fail8("Invalid private ANSI string output.");
 unsigned length=0;
 if(text)while(length<UINT16_MAX-1&&text[length])++length;
 *string=(wdm1413_unicode_string){.length=length,.maximum_length=text?length+1:0,.buffer=(uintptr_t)text};
}

static int32_t MS driver_unicode_to_ansi1413(wdm1413_unicode_string *result,
 const wdm1413_unicode_string *source,uint8_t allocate){
 if(driver_execution_level1413()||allocate>1||!interface_access1413(result,sizeof(*result),3)||
    !interface_access1413(source,sizeof(*source),1)||source->length>source->maximum_length||
    (source->length&1))return wdf_invalid1413;
 const WCHAR *input=(const void *)(uintptr_t)source->buffer;
 unsigned units=source->length/2;
 if(units&&!interface_access1413(input,source->length,1))return wdf_invalid1413;
 int bytes=units?f_WideCharToMultiByte(0,0,input,units,0,0,0,0):0;
 if((units&&!bytes)||bytes>=UINT16_MAX)return (int32_t)0xc000003eu;
 char *buffer=(void *)(uintptr_t)result->buffer;
 if(allocate){
  buffer=driver_pool_allocate1413(0x40,(unsigned)bytes+1,IF1413_STRING_TAG);
  if(!buffer)return (int32_t)0xc000009au;
 }else{
  if(result->maximum_length<=bytes)return (int32_t)0x80000005u;
  if(!interface_access1413(buffer,(unsigned)bytes+1,2))return wdf_invalid1413;
 }
 if(units&&f_WideCharToMultiByte(0,0,input,units,buffer,bytes,0,0)!=bytes){
  if(allocate)driver_pool_free1413(buffer,IF1413_STRING_TAG);
  return (int32_t)0xc000003eu;
 }
 buffer[bytes]=0;
 result->length=(uint16_t)bytes;
 if(allocate){result->buffer=(uintptr_t)buffer;result->maximum_length=(uint16_t)(bytes+1);}
 return 0;
}


static uint8_t MS driver_get_version1413(uint32_t *major,uint32_t *minor,uint32_t *build,
 wdm1413_unicode_string *service_pack){
 if((major&&!interface_access1413(major,sizeof(*major),2))||
    (minor&&!interface_access1413(minor,sizeof(*minor),2))||
    (build&&!interface_access1413(build,sizeof(*build),2))||
    (service_pack&&!interface_access1413(service_pack,sizeof(*service_pack),2)))
  fail8("Invalid private driver version output.");
 if(major)*major=windows_major148;
 if(minor)*minor=windows_minor148;
 if(build)*build=windows_build148;
 if(service_pack)*service_pack=(wdm1413_unicode_string){0};
 return 0; /* The exposed compatibility version is a free build. */
}

/* Internal Windows platform power-information providers are absent. */
static int32_t MS driver_power_information1413(unsigned level,const void *input,
 uint32_t input_size,void *output,uint32_t output_size){
 (void)level;
 if(driver_execution_level1413()||
    (input_size&&!interface_access1413(input,input_size,1))||
    (output_size&&!interface_access1413(output,output_size,2)))return wdf_invalid1413;
 return wdf_unsupported1413;
}

typedef int (MS *driver_once_callback1413)(uint64_t *,void *,void **);
extern int MS f_InitOnceExecuteOnce(uint64_t *,driver_once_callback1413,void *,void **);

static int32_t MS driver_run_once1413(uint64_t *once,driver_once_callback1413 callback,
 void *argument,void **result){
 if(driver_execution_level1413()>1||((uintptr_t)once&7u)||
    !interface_access1413(once,sizeof(*once),3)||
    (result&&!interface_access1413(result,sizeof(*result),2))||
    !driver_callback1413(feature_module1413,(uintptr_t)callback))return wdf_invalid1413;
 driver_enter_critical_region1413();
 int initialized=f_InitOnceExecuteOnce(once,callback,argument,result);
 driver_leave_critical_region1413();
 return initialized?0:(int32_t)0xc0000001u;
}

#include "wdm-ex-timer1413.inc"
#include "wdm-ex-work1413.inc"

/* Vista and later do not use this call to advance the power IRP queue. */
static void MS driver_start_next_power_irp1413(wdm1413_irp *request){
 (void)request;
}

/* Wake attribution belongs to the individual wait/wake request. */
static unsigned driver_wait_wake1413(const wdm1413_irp *request){
 if(!driver_irp_has_stack1413(request))return 0;
 const wdm1413_io_stack *stack=(const void *)(uintptr_t)request->current_stack;
 if(request->current_location>request->stack_count)--stack;
 if(sys8(W8_SYS_ACCESS,(uintptr_t)stack,sizeof(*stack),1,0,0))return 0;
 return stack->major_function==0x16&&stack->minor_function==0;
}

static uint8_t MS driver_get_system_wake1413(const wdm1413_irp *request){
 return driver_wait_wake1413(request) &&
        __atomic_load_n(&request->private_system_wake,__ATOMIC_ACQUIRE);
}

static void MS driver_set_system_wake1413(wdm1413_irp *request){
 if(driver_wait_wake1413(request))
  __atomic_store_n(&request->private_system_wake,1,__ATOMIC_RELEASE);
}

/* Record the state reported by each device object. The bus driver
 * performs the underlying hardware transition before reporting D0. */
static uint32_t MS driver_set_power_state1413(wdm1413_device_object *device,
                                               unsigned type,uint32_t state){
 unsigned level=driver_execution_level1413();
 if(!device||type!=1||state<1||state>4||level>(state==1?2u:1u))return 0;
 lock_enter142(&driver_device_lock1413);
 unsigned slot=driver_child_slot1413(device);
 uint32_t *reported=device==driver_device1413?&driver_device_power1413:
                    device==driver_usb_pdo1413?&driver_usb_pdo_power1413:
                    slot<8?&driver_child_power1413[slot]:0;
 uint32_t previous=0;
 if(reported){
  previous=*reported;
  *reported=state;
 }
 lock_leave142(&driver_device_lock1413);
 return previous;
}

/* No WNF provider is installed in the private driver host. Its ABI must
 * report the unavailable service rather than publish invented state. */
static int32_t MS wnf_unavailable1413(void){
 return (int32_t)0xc00000bbu;
}

static int32_t MS wnf_subscribe1413(void **subscription){
 if(!subscription)return (int32_t)0xc000000du;
 *subscription=0;
 return wnf_unavailable1413();
}
static void *driver_import1413(const char *dll,const char *name,unsigned ordinal){
 if(!case8(dll,"wdfldr.sys")){
  if((name&&equal8(name,"WdfLdrQueryInterface"))||ordinal==4)return (void *)wdf_query_loader1413;
  if((name&&equal8(name,"WdfRegisterClassLibrary"))||ordinal==5)return (void *)wdf_class_register1413;
  if((name&&equal8(name,"WdfVersionBind"))||ordinal==7)return (void *)wdf_bind1413;
  if((name&&equal8(name,"WdfVersionBindClass"))||ordinal==8)return (void *)wdf_class_bind1413;
  if((name&&equal8(name,"WdfVersionUnbind"))||ordinal==9)return (void *)wdf_unbind1413;
  if((name&&equal8(name,"WdfVersionUnbindClass"))||ordinal==10)return (void *)wdf_class_unbind1413;
  return 0;
 }
 if(!case8(dll,"wpprecorder.sys")){
  if((name&&equal8(name,"WppAutoLogStart"))||ordinal==3)return (void *)wpp_start1413;
  if((name&&equal8(name,"WppAutoLogStop"))||ordinal==4)return (void *)wpp_stop1413;
  if((name&&equal8(name,"WppAutoLogTrace"))||ordinal==5)return (void *)wpp_trace1413;
  if((name&&equal8(name,"imp_WppRecorderConfigure"))||ordinal==6)return (void *)wpp_configure1413;
  if((name&&equal8(name,"imp_WppRecorderLogCreate"))||ordinal==12)return (void *)wpp_create1413;
  if((name&&equal8(name,"imp_WppRecorderLogDelete"))||ordinal==13)return (void *)wpp_delete1413;
  if((name&&equal8(name,"imp_WppRecorderReplay"))||ordinal==17)return (void *)wpp_replay1413;
  return 0;
 }
 if(ordinal||!name)return 0;
 if(!case8(dll,"ntoskrnl.exe")&&equal8(name,"_purecall"))return (void *)driver_pure_call1413;
 if(!case8(dll,"ntoskrnl.exe")&&equal8(name,"RtlNumberOfSetBitsUlongPtr"))return (void *)driver_bits_set1413;
 if(!case8(dll,"hal.dll")&&equal8(name,"KeQueryPerformanceCounter"))return (void *)driver_performance_counter1413;
 if(!case8(dll,"usbd.sys")){
  if(equal8(name,"USBD_ParseDescriptors"))return (void *)driver_parse_descriptors1413;
  if(equal8(name,"USBD_ParseConfigurationDescriptorEx"))return (void *)driver_parse_configuration1413;
  return 0;
 }
 if(case8(dll,"ntoskrnl.exe"))return 0;
 if(equal8(name,"KeInitializeSpinLock"))return (void *)driver_spin_initialize1413;
 if(equal8(name,"KeAcquireSpinLockRaiseToDpc"))return (void *)driver_spin_acquire1413;
 if(equal8(name,"KeReleaseSpinLock"))return (void *)driver_spin_release1413;
 if(equal8(name,"KeGetCurrentIrql"))return (void *)driver_execution_level1413;
 if(equal8(name,"ExInterlockedInsertHeadList"))return (void *)driver_list_insert_head1413;
 if(equal8(name,"ExInterlockedInsertTailList"))return (void *)driver_list_insert_tail1413;
 if(equal8(name,"ExInterlockedRemoveHeadList"))return (void *)driver_list_remove_head1413;
 if(equal8(name,"RtlRegisterFeatureUsageProvider"))return (void *)driver_feature_register1413;
 if(equal8(name,"RtlUnregisterFeatureUsageProvider"))return (void *)driver_feature_unregister1413;
 if(equal8(name,"RtlArmFeatureUsageProviderFlushNotification"))return (void *)driver_feature_arm1413;
 if(equal8(name,"PoRegisterPowerSettingCallback"))return (void *)power_register1413;
 if(equal8(name,"PoUnregisterPowerSettingCallback"))return (void *)power_unregister1413;
 if(equal8(name,"PoSetPowerState"))return (void *)driver_set_power_state1413;
 if(equal8(name,"PoRequestPowerIrp"))return (void *)driver_request_power_irp1413;
 if(equal8(name,"ZwPowerInformation"))return (void *)driver_power_information1413;
 if(equal8(name,"RtlRunOnceExecuteOnce"))return (void *)driver_run_once1413;
 if(equal8(name,"PoFxRegisterDevice"))return (void *)pofx_register1413;
 if(equal8(name,"PoFxStartDevicePowerManagement"))return (void *)pofx_start1413;
 if(equal8(name,"PoFxActivateComponent"))return (void *)pofx_activate1413;
 if(equal8(name,"PoFxIdleComponent"))return (void *)pofx_idle1413;
 if(equal8(name,"PoFxSetDeviceIdleTimeout"))return (void *)pofx_timeout1413;
 if(equal8(name,"PoFxCompleteDevicePowerNotRequired"))return (void *)pofx_not_required1413;
 if(equal8(name,"PoFxReportDevicePoweredOn"))return (void *)pofx_powered1413;
 if(equal8(name,"PoFxUnregisterDevice"))return (void *)pofx_unregister1413;
 if(equal8(name,"PoStartNextPowerIrp"))return (void *)driver_start_next_power_irp1413;
 if(equal8(name,"PoGetSystemWake"))return (void *)driver_get_system_wake1413;
 if(equal8(name,"PoSetSystemWake"))return (void *)driver_set_system_wake1413;
 if(equal8(name,"ExSubscribeWnfStateChange"))return (void *)wnf_subscribe1413;
 if(equal8(name,"ExUnsubscribeWnfStateChange")||equal8(name,"ExQueryWnfStateData")||
    equal8(name,"ZwQueryWnfStateData"))return (void *)wnf_unavailable1413;
 if(equal8(name,"PoDirectedDripsSetDeviceFlags"))return (void *)driver_drips_set1413;
 if(equal8(name,"PoDirectedDripsClearDeviceFlags"))return (void *)driver_drips_clear1413;
 if(equal8(name,"DbgPrint"))return (void *)driver_debug_print_legacy1413;
 if(equal8(name,"DbgPrintEx"))return (void *)driver_debug_print1413;
 if(equal8(name,"RtlGetVersion"))return (void *)driver_version1413;
 if(equal8(name,"PsGetVersion"))return (void *)driver_get_version1413;
 if(equal8(name,"IoQueryFullDriverPath"))return (void *)driver_query_path1413;
 if(equal8(name,"RtlInitAnsiString"))return (void *)driver_ansi_init1413;
 if(equal8(name,"RtlUnicodeStringToAnsiString"))return (void *)driver_unicode_to_ansi1413;
 if(equal8(name,"RtlFreeAnsiString"))return (void *)driver_string_free1413;
 if(equal8(name,"ZwQuerySystemInformation"))return (void *)driver_query_system1413;
 if(equal8(name,"KeQueryTimeIncrement"))return (void *)driver_query_time_increment1413;
 if(equal8(name,"ExAcquireSpinLockShared"))return (void *)driver_ex_spin_shared1413;
 if(equal8(name,"ExAcquireSpinLockExclusive"))return (void *)driver_ex_spin_exclusive1413;
 if(equal8(name,"ExAcquireSpinLockSharedAtDpcLevel"))return (void *)driver_ex_spin_shared_dpc1413;
 if(equal8(name,"ExReleaseSpinLockShared"))return (void *)driver_ex_spin_release_shared1413;
 if(equal8(name,"ExReleaseSpinLockExclusive"))return (void *)driver_ex_spin_release_exclusive1413;
 if(equal8(name,"ExReleaseSpinLockSharedFromDpcLevel"))return (void *)driver_ex_spin_release_shared_dpc1413;
 if(equal8(name,"ExTryAcquirePushLockExclusiveEx"))return (void *)driver_push_try_exclusive1413;
 if(equal8(name,"ExAcquirePushLockExclusiveEx"))return (void *)driver_push_acquire_exclusive1413;
 if(equal8(name,"ExAcquirePushLockSharedEx"))return (void *)driver_push_acquire_shared1413;
 if(equal8(name,"ExReleasePushLockExclusiveEx"))return (void *)driver_push_release_exclusive1413;
 if(equal8(name,"ExReleasePushLockSharedEx"))return (void *)driver_push_release_shared1413;
 if(equal8(name,"ExQueueWorkItem")){
  executive_work1413.requested=1;
  return (void *)executive_work_queue1413;
 }
 if(equal8(name,"ExAllocateTimer"))return (void *)executive_timer_allocate1413;
 if(equal8(name,"ExSetTimer"))return (void *)executive_timer_set1413;
 if(equal8(name,"ExDeleteTimer"))return (void *)executive_timer_delete1413;
 if(equal8(name,"DbgkWerCaptureLiveKernelDump"))return (void *)driver_live_dump_unavailable1413;
 if(equal8(name,"RtlRecordFeatureUsage"))return (void *)driver_feature_record1413;
 if(equal8(name,"RtlQueryFeatureConfigurationChangeStamp"))return (void *)driver_config_stamp_query1413;
 if(equal8(name,"RtlQueryFeatureConfiguration"))return (void *)driver_config_query1413;
 if(equal8(name,"RtlRegisterFeatureConfigurationChangeNotification"))return (void *)driver_config_subscribe1413;
 if(equal8(name,"RtlUnregisterFeatureConfigurationChangeNotification"))return (void *)driver_config_unsubscribe1413;
 if(equal8(name,"RtlNotifyFeatureUsage"))return (void *)driver_feature_notify1413;
 if(equal8(name,"RtlRandomEx"))return (void *)driver_random_ex1413;
 if(equal8(name,"IoIncrementKeepAliveCount")||equal8(name,"IoDecrementKeepAliveCount"))
  return (void *)driver_file_keep_alive1413;
 if(equal8(name,"IoAllocateErrorLogEntry"))return (void *)driver_error_log_allocate1413;
 if(equal8(name,"IoWriteErrorLogEntry"))return (void *)driver_error_log_write1413;
 if(equal8(name,"IoFreeErrorLogEntry"))return (void *)driver_error_log_free1413;
 if(equal8(name,"IoAllocateIrp"))return (void *)driver_irp_allocate1413;
 if(equal8(name,"IoReuseIrp"))return (void *)driver_irp_reuse1413;
 if(equal8(name,"IoCancelIrp"))return (void *)driver_irp_cancel1413;
 if(equal8(name,"IoFreeIrp"))return (void *)driver_irp_free1413;
 if(equal8(name,"IoAllocateMdl"))return (void *)driver_mdl_allocate1413;
 if(equal8(name,"IoBuildPartialMdl"))return (void *)driver_mdl_partial1413;
 if(equal8(name,"IoFreeMdl"))return (void *)driver_mdl_free1413;
 if(equal8(name,"MmProbeAndLockPages"))return (void *)driver_mdl_probe_lock1413;
 if(equal8(name,"MmBuildMdlForNonPagedPool"))return (void *)driver_mdl_build_nonpaged1413;
 if(equal8(name,"MmMapLockedPagesSpecifyCache"))return (void *)driver_mdl_map1413;
 if(equal8(name,"MmUnmapLockedPages"))return (void *)driver_mdl_unmap1413;
 if(equal8(name,"MmUnlockPages"))return (void *)driver_mdl_unlock1413;
 if(equal8(name,"wcsncmp"))return (void *)driver_wcsncmp1413;
 if(equal8(name,"_wcsnicmp"))return (void *)driver_wcsnicmp1413;
 if(equal8(name,"KeQuerySystemTimePrecise"))return (void *)driver_query_system_time_precise1413;
 if(equal8(name,"ExAllocatePoolWithTag"))return (void *)driver_pool_allocate_legacy1413;
 if(equal8(name,"ExAllocatePoolWithQuotaTag"))return (void *)driver_pool_allocate_quota1413;
 if(equal8(name,"ExAllocatePool2"))return (void *)driver_pool_allocate1413;
 if(equal8(name,"ExFreePoolWithTag"))return (void *)driver_pool_free1413;
 if(equal8(name,"ExFreePool"))return (void *)driver_pool_free_untagged1413;
 if(equal8(name,"IoAttachDeviceToDeviceStack"))return (void *)driver_attach_device1413;
 if(equal8(name,"IoDetachDevice"))return (void *)driver_detach_device1413;
 if(equal8(name,"IoGetAttachedDeviceReference"))return (void *)driver_get_attached_device1413;
 if(equal8(name,"IoGetDeviceProperty"))return (void *)driver_get_registry_property1413;
 if(equal8(name,"IoGetDevicePropertyData"))return (void *)driver_get_device_property1413;
 if(equal8(name,"IoSetDevicePropertyData"))return (void *)driver_set_device_property1413;
 if(equal8(name,"IoSetDeviceInterfaceState"))return (void *)driver_set_interface_state1413;
 if(equal8(name,"IoGetDeviceInterfaces"))return (void *)driver_get_interfaces1413;
 if(equal8(name,"IoRegisterDeviceInterface"))return (void *)driver_register_interface1413;
 if(equal8(name,"IoOpenDeviceInterfaceRegistryKey"))return (void *)wdm_registry_open_interface1413;
 if(equal8(name,"IoGetDeviceInterfacePropertyData"))return (void *)driver_get_interface_property1413;
 if(equal8(name,"IoSetDeviceInterfacePropertyData"))return (void *)driver_set_interface_property1413;
 if(equal8(name,"IoGetLowerDeviceObject"))return (void *)driver_get_lower_device1413;
 if(equal8(name,"ObfReferenceObject"))return (void *)driver_reference_device1413;
 if(equal8(name,"ObfDereferenceObject"))return (void *)driver_dereference_device1413;
 if(equal8(name,"KeEnterCriticalRegion"))return (void *)driver_enter_critical_region1413;
 if(equal8(name,"KeLeaveCriticalRegion"))return (void *)driver_leave_critical_region1413;
 if(equal8(name,"KeAreApcsDisabled"))return (void *)driver_apcs_disabled1413;
 if(equal8(name,"KeInitializeDpc"))return (void *)driver_dpc_init1413;
 if(equal8(name,"KeInsertQueueDpc"))return (void *)driver_dpc_insert1413;
 if(equal8(name,"KeIsExecutingDpc"))return (void *)driver_is_executing_dpc1413;
 if(equal8(name,"KeInitializeTimer"))return (void *)driver_timer_initialize1413;
 if(equal8(name,"KeInitializeTimerEx"))return (void *)driver_timer_initialize_ex1413;
 if(equal8(name,"KeSetTimer"))return (void *)driver_timer_set1413;
 if(equal8(name,"KeCancelTimer"))return (void *)driver_timer_cancel1413;
 if(equal8(name,"KeInitializeEvent"))return (void *)driver_event_init1413;
 if(equal8(name,"KeSetEvent"))return (void *)driver_event_set1413;
 if(equal8(name,"KeClearEvent"))return (void *)driver_event_clear1413;
 if(equal8(name,"KeInitializeMutex"))return (void *)driver_mutex_init1413;
 if(equal8(name,"KeReleaseMutex"))return (void *)driver_mutex_release1413;
 if(equal8(name,"KeResetEvent"))return (void *)driver_event_reset1413;
 if(equal8(name,"KeWaitForSingleObject"))return (void *)driver_event_wait1413;
 if(equal8(name,"ProbeForRead"))return (void *)driver_probe_read1413;
 if(equal8(name,"ProbeForWrite"))return (void *)driver_probe_write1413;
 if(equal8(name,"KeBugCheckEx"))return (void *)driver_bugcheck1413;
 if(equal8(name,"SeSinglePrivilegeCheck"))return (void *)driver_check_privilege1413;
 if(equal8(name,"SeQuerySessionIdToken"))return (void *)driver_query_token_session1413;
 if(equal8(name,"PsReferencePrimaryToken"))return (void *)driver_reference_primary_token1413;
 if(equal8(name,"PsDereferencePrimaryToken"))return (void *)driver_dereference_primary_token1413;
 if(equal8(name,"IoGetInitiatorProcess"))return (void *)driver_initiator_process1413;
 if(equal8(name,"IoGetRequestorProcess"))return (void *)driver_requestor_process1413;
 if(equal8(name,"PsGetCurrentProcessId"))return (void *)driver_current_pid1413;
 if(equal8(name,"PsGetCurrentThreadId"))return (void *)driver_current_tid1413;
 if(equal8(name,"PsGetProcessImageFileName"))return (void *)driver_process_image_name1413;
 if(equal8(name,"PsGetProcessId"))return (void *)driver_process_pid1413;
 if(equal8(name,"_vsnprintf"))return (void *)driver_vsnprintf1413;
 if(equal8(name,"_vsnwprintf"))return resolve8("msvcrt.dll",name,0);
 if(equal8(name,"KseQueryDeviceFlags"))return (void *)driver_shim_device_flags1413;
 if(equal8(name,"KdRefreshDebuggerNotPresent"))return (void *)driver_debugger_not_present1413;
 if(equal8(name,"RtlFindMessage"))return (void *)driver_find_message1413;
 if(equal8(name,"RtlGetActiveConsoleId"))return (void *)driver_active_console1413;
 if(equal8(name,"IoGetRequestorSessionId"))return (void *)driver_requestor_session1413;
 if(equal8(name,"__C_specific_handler"))return (void *)driver_seh1413;
 if(equal8(name,"ZwOpenKey"))return (void *)wdm_registry_open1413;
 if(equal8(name,"ZwCreateKey"))return (void *)wdm_registry_create1413;
 if(equal8(name,"IoOpenDeviceRegistryKey"))return (void *)wdm_registry_open_device1413;
 if(equal8(name,"ZwQueryValueKey"))return (void *)wdm_registry_query1413;
 if(equal8(name,"RtlQueryRegistryValues")||equal8(name,"RtlQueryRegistryValuesEx"))
  return (void *)wdm_registry_query_table1413;
 if(equal8(name,"ZwSetValueKey"))return (void *)wdm_registry_set1413;
 if(equal8(name,"ZwClose"))return (void *)wdm_registry_close1413;
 if(equal8(name,"IoInvalidateDeviceRelations"))return (void *)driver_invalidate_relations1413;
 if(equal8(name,"IoCreateDevice"))return (void *)driver_create_device1413;
 if(equal8(name,"IoDeleteDevice"))return (void *)driver_delete_device1413;
 if(equal8(name,"IoAllocateDriverObjectExtension"))return (void *)driver_extension_allocate1413;
 if(equal8(name,"IoGetDriverObjectExtension"))return (void *)driver_extension_get1413;
 if(equal8(name,"EtwActivityIdControl"))return (void *)driver_activity_control1413;
 if(equal8(name,"EtwRegister"))return (void *)driver_etw_register1413;
 if(equal8(name,"EtwUnregister"))return (void *)driver_etw_unregister1413;
 if(equal8(name,"EtwWriteTransfer"))return (void *)driver_etw_write_transfer1413;
 if(equal8(name,"EtwWrite"))return (void *)driver_etw_write1413;
 if(equal8(name,"EtwSetInformation"))return (void *)driver_etw_information1413;
 if(equal8(name,"KeInitializeGuardedMutex"))return (void *)driver_guarded_mutex_init1413;
 if(equal8(name,"KeAcquireGuardedMutex"))return (void *)driver_fast_mutex_acquire_safe1413;
 if(equal8(name,"KeReleaseGuardedMutex"))return (void *)driver_fast_mutex_release_safe1413;
 if(equal8(name,"ExAcquireFastMutex"))return (void *)driver_fast_mutex_acquire_safe1413;
 if(equal8(name,"ExReleaseFastMutex"))return (void *)driver_fast_mutex_release_safe1413;
 if(equal8(name,"ExAcquireFastMutexUnsafe"))return (void *)driver_fast_mutex_acquire1413;
 if(equal8(name,"ExReleaseFastMutexUnsafe"))return (void *)driver_fast_mutex_release1413;
 if(equal8(name,"MmGetSystemRoutineAddress"))return (void *)driver_routine_address1413;
 if(equal8(name,"IoAcquireCancelSpinLock"))return (void *)driver_cancel_acquire1413;
 if(equal8(name,"IoReleaseCancelSpinLock"))return (void *)driver_cancel_release1413;
 if(equal8(name,"IoAllocateWorkItem"))return (void *)driver_work_allocate1413;
 if(equal8(name,"IoFreeWorkItem"))return (void *)driver_work_free1413;
 if(equal8(name,"IoQueueWorkItem"))return (void *)driver_work_queue1413;
 if(equal8(name,"IoWMIRegistrationControl"))return (void *)driver_wmi_control1413;
 if(equal8(name,"IoWMIDeviceObjectToProviderId"))return (void *)driver_wmi_provider1413;
 if(equal8(name,"IoWMIWriteEvent"))return (void *)driver_wmi_write_event1413;
 if(equal8(name,"IoSetCompletionRoutineEx"))return (void *)driver_set_completion_ex1413;
 if(equal8(name,"PoCallDriver"))return (void *)driver_power_call1413;
 if(equal8(name,"IofCallDriver"))return (void *)driver_call_lower1413;
 if(equal8(name,"IofCompleteRequest"))return (void *)driver_complete1413;
 if(equal8(name,"RtlInitUnicodeString"))return (void *)driver_string_init1413;
 if(equal8(name,"RtlFreeUnicodeString"))return (void *)driver_string_free1413;
 if(equal8(name,"RtlCopyUnicodeString"))return (void *)driver_string_copy1413;
 if(equal8(name,"RtlCompareMemory"))return (void *)driver_compare_memory1413;
 if(equal8(name,"RtlGUIDFromString"))return (void *)driver_guid_from_string1413;
 if(equal8(name,"IoInitializeRemoveLockEx"))return (void *)driver_remove_init1413;
 if(equal8(name,"IoAcquireRemoveLockEx"))return (void *)driver_remove_acquire1413;
 if(equal8(name,"IoReleaseRemoveLockEx"))return (void *)driver_remove_release1413;
 if(equal8(name,"IoReleaseRemoveLockAndWaitEx"))return (void *)driver_remove_wait1413;
 return 0;
}
#endif
#define MODULES141 32u
#define IMAGE141_LIMIT W8_PE_IMAGE_MAX
#define ARENA141 W8_PE_ARENA_BASE
static module141 modules141[MODULES141];
static lock142 loader_lock142;
#ifdef ENGINE_M14
typedef struct {
 uint64_t section,mapped_base,image_base;
 uint32_t image_size,flags;
 uint16_t load_order,init_order,load_count,name_offset;
 char path[256];
} driver_module_record1413;
typedef struct {uint32_t count;driver_module_record1413 records[];} driver_module_list1413;
_Static_assert(sizeof(driver_module_record1413)==296,"AMD64 module information entry");
_Static_assert(offsetof(driver_module_list1413,records)==8,"AMD64 module information header");

static int32_t MS driver_query_system1413(unsigned type,void *output,uint32_t bytes,uint32_t *required){
 if(type!=11)return (int32_t)0xc0000003u;
 if(driver_execution_level1413()||
    (required&&!interface_access1413(required,sizeof(*required),2)))return wdf_invalid1413;
 lock_enter142(&loader_lock142);
 unsigned count=0;
 for(unsigned i=0;i<MODULES141;i++)if(modules141[i].state&&
     modules141[i].subsystem==W8_IMAGE_NATIVE_SUBSYSTEM1413)++count;
 unsigned size=sizeof(driver_module_list1413)+count*sizeof(driver_module_record1413);
 if(required)*required=size;
 int32_t status=(int32_t)0xc0000004u;
 if(bytes>=size){
  if(interface_access1413(output,size,2)){
   driver_module_list1413 *list=output;
   memset(list,0,size);
   list->count=count;
   unsigned index=0;
   for(unsigned i=0;i<MODULES141;i++){
    const module141 *module=&modules141[i];
    if(!module->state||module->subsystem!=W8_IMAGE_NATIVE_SUBSYSTEM1413)continue;
    driver_module_record1413 *record=&list->records[index++];
    record->mapped_base=record->image_base=(uintptr_t)module->base;
    record->image_size=module->size;
    record->load_order=(uint16_t)i;
    record->load_count=(uint16_t)(module->references>UINT16_MAX?UINT16_MAX:module->references);
    for(unsigned n=0;n<sizeof(record->path)-1&&module->path[n];n++){
     char ch=module->path[n];
     if(ch=='/')record->name_offset=(uint16_t)(n+1);
     record->path[n]=ch=='/'?'\\':ch;
    }
   }
   status=0;
  }else status=wdf_invalid1413;
 }
 lock_leave142(&loader_lock142);
 return status;
}
#endif

static unsigned loading141,forwarding141,sequence141,inspect141;
static int parent141=-1;
static uint16_t u16(const void*p){uint16_t v;memcpy(&v,p,2);return v;}
static uint32_t u32(const void*p){uint32_t v;memcpy(&v,p,4);return v;}
static uint64_t u64(const void*p){uint64_t v;memcpy(&v,p,8);return v;}
static unsigned range141(uint64_t off,uint64_t bytes,uint64_t size){return off<=size&&bytes<=size-off;}
static void* rva141(module141*m,uint64_t rva,uint64_t bytes){if(!range141(rva,bytes,m->size))fail8("The Windows image contains an invalid relative address.");return m->base+rva;}
static const char* name141(module141*m,uint64_t rva){const char*p=rva141(m,rva,1);for(unsigned i=0;i<512&&i<m->size-rva;++i)if(!p[i])return p;fail8("The Windows image contains an unterminated name.");}
static const char* basename141(const char*p){const char*last=p;for(unsigned i=0;p[i];++i)if(p[i]=='/'||p[i]=='\\')last=p+i+1;return last;}
static int slot141(uint64_t base){for(unsigned i=0;i<MODULES141;++i)if(modules141[i].state&&(uint64_t)(uintptr_t)modules141[i].base==base)return (int)i;return -1;}
/* Snapshot the calling process's mapped PE images under the loader lock.
 * Built-in providers are not mapped PE images. */
unsigned pe8_snapshot36(uint64_t *handles,unsigned capacity){
 uint64_t bases[MODULES141];
 unsigned count=0;
 lock_enter142(&loader_lock142);
 for(unsigned i=0;i<MODULES141;++i)
  if(modules141[i].state==2)bases[count++]=(uintptr_t)modules141[i].base;
 lock_leave142(&loader_lock142);
 if(capacity>count)capacity=count;
 if(capacity)memcpy(handles,bases,capacity*sizeof(*handles));
 return count;
}
uint64_t pe8_main(void){return modules141[0].state?(uint64_t)(uintptr_t)modules141[0].base:0;}
uint64_t pe8_module(const char *name){
 const char *leaf=basename141(name);
 for(unsigned i=0;i<MODULES141;++i){
  module141 *module=modules141+i;
  if(module->state&&module->subsystem!=W8_IMAGE_NATIVE_SUBSYSTEM1413&&!case8(module->name,leaf))
   return (uintptr_t)module->base;
 }
 return 0;
}
const char*pe8_path(uint64_t base){int i=slot141(base);return i<0?0:modules141[i].path;}
#ifdef ENGINE_M14
#include "ntdll36_image.inc"
#include "kernel3236_image.inc"
#include "wsock3236_image.inc"
#include "ws2_3236_image.inc"
#include "rpcrt436_image.inc"
typedef struct {
 unsigned provider;
 const char *name,*path;
 const unsigned char *data;
 size_t size;
} system_image36;
static const system_image36 builtin36[]={
 {30,"ntdll.dll",SYSTEM_NT_PATH36,ntdll36_image,sizeof(ntdll36_image)},
 {45,"rpcrt4.dll",SYSTEM_RPC_PATH36,rpcrt436_image,sizeof(rpcrt436_image)},
 {44,"wsock32.dll",SYSTEM_WS_PATH36,wsock3236_image,sizeof(wsock3236_image)},
 {37,"ws2_32.dll",SYSTEM_WS2_PATH36,ws2_3236_image,sizeof(ws2_3236_image)},
 {1,"kernel32.dll",SYSTEM_K32_PATH36,kernel3236_image,sizeof(kernel3236_image)}
};
#define BUILTIN_COUNT36 (sizeof(builtin36)/sizeof(builtin36[0]))
static const system_image36 *system_name36(const char *name){
 for(unsigned i=0;i<BUILTIN_COUNT36;++i)
  if(!case8(name,builtin36[i].name))return builtin36+i;
 return 0;
}
#endif
static unsigned read_exact141(int file,uint64_t size,uint64_t off,void *out,unsigned bytes){
#ifdef ENGINE_M14
 if(file<=-2&&file>=-1-(int)BUILTIN_COUNT36){
  const system_image36 *image=builtin36+(-2-file);
  if(size!=image->size||!range141(off,bytes,size))return 0;
  memcpy(out,image->data+off,bytes);
  return 1;
 }
#endif
 return range141(off,bytes,size)&&seek8(file,(int64_t)off,0)==(int64_t)off&&read8(file,out,bytes)==(int)bytes;
}
static void read141(int file,uint64_t size,uint64_t off,void *out,unsigned bytes){
 if(!read_exact141(file,size,off,out,bytes))fail8("The Windows image is truncated or could not be read.");
}
static uint64_t reject_unmapped_image141(int file,unsigned *error,const char *message){
#ifdef ENGINE_M14
 if(driver_image1413&&error){close8(file);*error=193;return 0;}
#else
 (void)file;
 (void)error;
#endif
 fail8(message);
}
static unsigned leaf141(const char*name){unsigned n=0;for(;name[n];++n)if(n>=95||name[n]=='/'||name[n]=='\\'||name[n]==':'||(unsigned char)name[n]<32)return 0;return n&&name[0]!='.';}
static unsigned candidate141(const char*folder,const char*name,char*out){
 copy8(out,folder,256);if(len8(out)+len8(name)+2>=256)return 0;append8(out,"/",256);append8(out,name,256);w8_file_info info;if(!stat8(out,&info))return info.kind==1;
 for(unsigned at=0;at<1024;){int64_t next=(int64_t)sys8(W8_SYS_ENUM,(uint64_t)folder,(uint64_t)&info,at,0,0);if(next<=0)break;at=(unsigned)next;if(info.kind==1&&!case8(info.name,name)){copy8(out,folder,256);append8(out,"/",256);append8(out,info.name,256);return 1;}}return 0;
}
#ifdef ENGINE_M14
static unsigned dependency_path_owned141(const char *path){
 const char *root=job8->product_root;
 unsigned n=len8(root);
 if(n&&len8(path)>n&&!memcmp(path,root,n)&&path[n]=='/')return 1;
 /* This DLL implements the Engacer MSI service, alongside its own worker. */
 return equal8(path,"/System/Windows/Installer/msi.dll")&&
        equal8(modules141[0].path,"/System/Windows/Installer/msiexec.exe");
}
static unsigned system_candidate141(const char *name,char *path,unsigned *missing){
 char directory[256];
 copy8(directory,job8->product_root,sizeof(directory));
 if(len8(directory)+sizeof("/System/System32")>sizeof(directory))return 0;
 append8(directory,"/System/System32",sizeof(directory));
 if(candidate141(directory,name,path))return 1;
 int64_t result=(int64_t)sys8(W8_SYS_DEPENDENCY1412,(uintptr_t)name,W8_DEPENDENCY_LIBRARY1412,(uintptr_t)path,0,0);
 if(missing)*missing=result==-2;
 return result==0;
}
static struct {uint64_t cookie;char path[256];} dll_directories1411[8];
static char search_dir36[256];
unsigned pe8_set_directory36(const char *path){
 if(path&&*path&&!dependency_path_owned141(path))return 0;
 lock_enter142(&loader_lock142);
 copy8(search_dir36,path?path:"",sizeof(search_dir36));
 lock_leave142(&loader_lock142);
 return 1;
}
static uint64_t dll_directory_sequence1411;
uint64_t pe8_add_directory1411(const char *path){
 if(!dependency_path_owned141(path))return 0;
 lock_enter142(&loader_lock142);
 unsigned slot=0;
 while(slot<8&&dll_directories1411[slot].cookie)++slot;
 uint64_t cookie=0;
 if(slot<8&&dll_directory_sequence1411<UINT64_MAX-1){
  cookie=++dll_directory_sequence1411;
  copy8(dll_directories1411[slot].path,path,256);
  dll_directories1411[slot].cookie=cookie;
 }
 lock_leave142(&loader_lock142);
 return cookie;
}
unsigned pe8_remove_directory1411(uint64_t cookie){
 if(!cookie)return 0;
 lock_enter142(&loader_lock142);
 unsigned slot=0;
 while(slot<8&&dll_directories1411[slot].cookie!=cookie)++slot;
 if(slot<8)dll_directories1411[slot].cookie=0;
 lock_leave142(&loader_lock142);
 return slot<8;
}
#endif
#ifdef ENGINE_M14
#include "dependencies1411.inc"
#endif
#include "resource144.inc"

static int32_t MS driver_find_message1413(uint64_t image,unsigned table,unsigned language,
                                         unsigned message,const void **entry){
 const int32_t invalid=(int32_t)0xc000000du,bad_image=(int32_t)0xc000007bu;
 if(!image||!table||table>UINT16_MAX||language>UINT16_MAX||!entry||
    driver_execution_level1413()>1||sys8(W8_SYS_ACCESS,(uintptr_t)entry,sizeof(*entry),2,0,0))
  return invalid;
 unsigned error=0;
 uint64_t resource=pe8_find_resource(image,(const WCHAR *)(uintptr_t)table,
                                    (const WCHAR *)(uintptr_t)1,language,language!=0,&error);
 if(!resource){
  switch(error){
  case 126:return (int32_t)0xc0000135u;
  case 1812:return (int32_t)0xc0000089u;
  case 1813:return (int32_t)0xc000008au;
  case 1814:return (int32_t)0xc000008bu;
  case 1815:return (int32_t)0xc0000204u;
  case 8:case 1816:return (int32_t)0xc000009au;
  default:return bad_image;
  }
 }
 const void *raw;
 unsigned bytes;
 if(pe8_resource_data(image,resource,&raw,&bytes)||bytes<4)return bad_image;
 const uint8_t *data=raw;
 uint32_t count=u32(data);
 if(count>(bytes-4)/12)return bad_image;
 for(uint32_t i=0;i<count;i++){
  const uint8_t *block=data+4+12*i;
  uint32_t first=u32(block),last=u32(block+4),offset=u32(block+8);
  if(first>last)return bad_image;
  if(message<first||message>last)continue;
  if(offset<4+12*count||offset>bytes)return bad_image;
  uint32_t remaining=message-first;
  for(;;){
   if(bytes-offset<4)return bad_image;
   uint16_t length=u16(data+offset);
   if(length<4||length>bytes-offset)return bad_image;
   if(!remaining){
    const void *found=data+offset;
    memcpy(entry,&found,sizeof(found));
    return 0;
   }
   --remaining;
   offset+=length;
  }
 }
 return (int32_t)0xc0000109u;
}

#include "actctx-loader1411.inc"
static uint64_t load141_with_search(const char*,unsigned,unsigned*,unsigned);
static uint64_t load141(const char *path,unsigned external,unsigned *error){
 return load141_with_search(path,external,error,0);
}
static unsigned candidate_in_module_directory141(unsigned index,const char *name,char *path){
 char folder[256];
 copy8(folder,modules141[index].path,sizeof(folder));
 unsigned n=len8(folder);
 while(n&&folder[n-1]!='/')--n;
 if(!n)return 0;
 folder[n-1]=0;
 return candidate141(folder,name,path);
}
#ifdef ENGINE_M14
/* Set only by a failed module search during direct executable binding.
   A failed symbol lookup in a present DLL must not suggest a new package. */
static const char *absent_import13;
static const unsigned import_version13[4]={W8_IMPORT_MAJOR13,0,0,0};
#endif
static uint64_t dependency141(int owner,const char*name){
 if(owner<0||!leaf141(name))return 0;uint64_t found=pe8_module(name);
 if(!found){
  char path[256];unsigned flags=modules141[owner].search_flags;
  unsigned located=(!flags||(flags&0x100u))&&candidate_in_module_directory141((unsigned)owner,name,path);
  if(!located&&(!flags||(flags&0x200u)))located=candidate_in_module_directory141(0,name,path);
#ifdef ENGINE_M14
  if(!located&&(!flags||(flags&0x400u))&&search_dir36[0])
   located=candidate141(search_dir36,name,path);
  if(!located&&(flags&0x400u))
   for(unsigned i=0;i<8&&!located;++i)
    if(dll_directories1411[i].cookie)located=candidate141(dll_directories1411[i].path,name,path);
  unsigned missing13=0;
  if(!located&&(!flags||(flags&0x800u)))located=system_candidate141(name,path,&missing13);
#endif
  if(!located){
#ifdef ENGINE_M14
   if(missing13&&!owner&&!forwarding141&&loading141==1)absent_import13=name;
#endif
   return 0;
  }
  found=load141_with_search(path,0,0,flags);
 }
 int child=slot141(found);if(child>=0)modules141[owner].dependencies|=UINT32_C(1)<<(unsigned)child;return found;
}
static void*pe8_import_impl142(const char*dll,const char*name,unsigned ordinal){uint64_t module=dependency141(parent141,dll);return module?pe8_symbol(module,name,ordinal):0;}
static void*pe8_symbol_impl142(uint64_t base,const char*name,unsigned ordinal){
 int index=slot141(base);if(index<0)return 0;module141*m=modules141+index;if(!m->exports||m->export_size<40)return 0;
 uint8_t*e=rva141(m,m->exports,m->export_size);uint32_t first=u32(e+16),functions=u32(e+20),names=u32(e+24),selected=UINT32_MAX;
 if(functions>65536||names>65536)fail8("The Windows export table exceeds its bound.");
 if(ordinal){if(ordinal<first||ordinal-first>=functions)return 0;selected=ordinal-first;}
 else if(name){uint8_t*n=rva141(m,u32(e+32),(uint64_t)names*4),*o=rva141(m,u32(e+36),(uint64_t)names*2);for(unsigned i=0;i<names;++i)if(equal8(name141(m,u32(n+i*4)),name)){selected=u16(o+i*2);break;}}
 if(selected>=functions)return 0;uint32_t result=u32((uint8_t*)rva141(m,u32(e+28),(uint64_t)functions*4)+selected*4);if(!result)return 0;
 if(result>=m->exports&&result-m->exports<m->export_size){
#ifdef ENGINE_M14
  if(m->subsystem==W8_IMAGE_NATIVE_SUBSYSTEM1413)return 0;
#endif
  if(++forwarding141>32)fail8("The Windows export forwarder chain is cyclic or too deep.");const char*forward=name141(m,result);if(len8(forward)>=m->export_size-(result-m->exports))fail8("The Windows export forwarder is outside its directory.");
  char dll[96];unsigned n=0;while(forward[n]&&forward[n]!='.'&&n<80){dll[n]=forward[n];++n;}if(forward[n]!='.')fail8("The Windows export forwarder is malformed.");dll[n]=0;append8(dll,".dll",96);const char*symbol=forward+n+1;unsigned ord=0;
  if(*symbol=='#'){++symbol;if(!*symbol)fail8("The forwarded ordinal is empty.");for(;*symbol;++symbol){if(*symbol<'0'||*symbol>'9'||ord>6553)fail8("The forwarded ordinal is invalid.");ord=ord*10+(unsigned)(*symbol-'0');}if(!ord||ord>65535)fail8("The forwarded ordinal is invalid.");symbol=0;}
  int old=parent141;parent141=index;void*resolved=resolve8(dll,symbol,ord);parent141=old;--forwarding141;return resolved;
 }
 return rva141(m,result,1);
}
#ifdef ENGINE_M14
static void *driver_export_import1413(module141 *owner,const char *dll,const char *name,unsigned ordinal){
 char path[256];
 if(!candidate_in_module_directory141((unsigned)(owner-modules141),dll,path)||
    !dependency_path_owned141(path))return 0;
 int index=-1;
 for(unsigned i=1;i<MODULES141;++i){
  if(modules141[i].state&&!case8(modules141[i].name,dll)){
   index=(int)i;
   break;
  }
 }
 if(index>=0){
  if(modules141[index].state!=2||case8(modules141[index].path,path))return 0;
 }else{
  unsigned error=0;
  index=slot141(load141(path,1,&error));
  if(index<0)return 0;
 }
 /* The recursive PE dependency pass can map this app-private provider before
  * its owner's imports are bound. Record it here so DllInitialize runs before
  * DriverEntry, regardless of which loader path first mapped the image. */
 driver_export_mapped1413|=UINT32_C(1)<<index;
 module141 *provider=&modules141[index];
 void *symbol=pe8_symbol_impl142((uintptr_t)provider->base,name,ordinal);
 if(!symbol||!driver_callback1413(provider,(uintptr_t)symbol))return 0;
 owner->dependencies|=UINT32_C(1)<<index;
 print8("Resolved app-private driver export: ");print8(dll);print8("!");
 if(name)print8(name);else number8(ordinal);print8("\n");
 return symbol;
}

/* The entire sentinel page is noncanonical on both AMD64 address widths. */
static const uintptr_t driver_bad_pointer1413=UINT64_C(0x8000000000000000);
#endif
#ifdef ENGINE_M14
/* The internal path pointer identifies the embedded source. A path supplied
 * by an application, including an identical spelling, is never trusted. */
static uint64_t load_system36(const system_image36 *image){
 if(!modules141[0].state||driver_image1413||inspect141)return 0;
 uint64_t base=pe8_module(image->name);
 if(!base)base=load141(image->path,0,0);
 int i=slot141(base);
 if(i<=0||!modules141[i].pinned||case8(modules141[i].path,image->path))return 0;
 return base;
}
uint64_t pe8_system36(unsigned provider){
 lock_enter142(&loader_lock142);
 uint64_t base=0;
 for(unsigned i=0;i<BUILTIN_COUNT36;++i)
  if(builtin36[i].provider==provider)base=load_system36(builtin36+i);
 lock_leave142(&loader_lock142);
 return base;
}
#endif
static unsigned imports141(module141*m,uint32_t address,uint32_t bytes,unsigned delay,unsigned bind){
#ifdef ENGINE_M14
 unsigned reported13=0;
#endif
 if(!address){if(bytes)fail8("The Windows import directory has no address.");return 0;}unsigned stride=delay?32:20,terminated=0,count=0,missing=0,deferred=0;
 rva141(m,address,bytes);
 for(uint64_t off=0;off+stride<=bytes;off+=stride){uint8_t*d=rva141(m,(uint64_t)address+off,stride);unsigned any=0;for(unsigned i=0;i<stride;i+=4)any|=u32(d+i);if(!any){terminated=1;break;}
  uint32_t name=delay?u32(d+4):u32(d+12),iat=delay?u32(d+12):u32(d+16),lookup=delay?u32(d+16):u32(d);if(delay&&u32(d)!=1)fail8("Unsupported Windows delay-import address format.");if(!lookup&&!delay)lookup=iat;if(!lookup||!iat)fail8("The Windows import arrays are missing.");const char*dll=name141(m,name);if(!leaf141(dll))fail8("The Windows import DLL name is invalid.");
  if(delay){if(u32(d+8))rva141(m,u32(d+8),8);if(u32(d+20))rva141(m,u32(d+20),8);if(u32(d+24))rva141(m,u32(d+24),8);}
#ifdef ENGINE_M14
  unsigned n13=len8(dll),required13=bind&&!delay&&!driver_image1413&&m==modules141&&
   !m->dll&&job8->command==W8_RUN&&dependency_path_owned141(m->path)&&
   n13>4&&!case8(dll+n13-4,".dll");
  unsigned missing_before13=missing;
#endif
  unsigned ended=0;for(unsigned i=0;i<4096;++i){uint64_t thunk=u64(rva141(m,(uint64_t)lookup+(uint64_t)i*8,8));rva141(m,(uint64_t)iat+(uint64_t)i*8,8);if(!thunk){ended=1;break;}
   unsigned ordinal=0;const char*symbol=0;if(thunk>>63){if(thunk&UINT64_C(0x7fffffffffff0000))fail8("The Windows ordinal import is invalid.");ordinal=(unsigned)(thunk&65535);if(!ordinal)fail8("The Windows ordinal import is zero.");}else{if(thunk>UINT32_MAX-2)fail8("The Windows name import is invalid.");rva141(m,thunk,2);symbol=name141(m,thunk+2);}
   ++count;
   if(bind&&!delay){
    void *fn;
#ifdef ENGINE_M14
    absent_import13=0;
    if(driver_image1413){
     if(symbol&&!case8(dll,"ntoskrnl.exe")&&equal8(symbol,"MmBadPointer"))
      fn=(void *)&driver_bad_pointer1413;
     else{
      fn=driver_import1413(dll,symbol,ordinal);
      if(!fn&&case8(dll,"ntoskrnl.exe")&&case8(dll,"wpprecorder.sys"))
       fn=driver_export_import1413(m,dll,symbol,ordinal);
      unsigned dll_length=len8(dll);
      if(!fn&&dll_length>4&&case8(dll+dll_length-4,".sys"))
       fn=driver_export_import1413(m,dll,symbol,ordinal);
     }
    }else if(!case8(dll,"engacer36.dll")){
     const system_image36 *owner=system_name36(m->name);
     if(!owner||!m->pinned||case8(m->path,owner->path)||!symbol||
        len8(symbol)<=3||memcmp(symbol,"Eg_",3))
      fail8("Private system service import declined.");
     fn=resolve8(owner->name,symbol+3,0);
     if(!fn)fail8("A required native system service is unavailable.");
    }else if(system_name36(dll)){
     uint64_t base=load_system36(system_name36(dll));
     fn=base?pe8_symbol_impl142(base,symbol,ordinal):0;
    }else
#endif
     fn=resolve8(dll,symbol,ordinal);
#ifdef ENGINE_M14
    if(!fn&&!driver_image1413){
     fn=static_refusal8(dll,symbol,ordinal);
     if(fn){
      /* The trace identifies the descriptor and slot in the original PE.
       * Keep the visible sample bounded without skipping later bindings. */
      sys8(W8_SYS_OUTPUT,0,0,4,m->size,((off/stride)<<32)|i);
      if(++deferred<=24){
       print8("Unavailable on call: ");print8(dll);print8("!");
       if(symbol)print8(symbol);else number8(ordinal);
       print8("\n");
      }
     }
    }
#endif
    if(!fn){
#ifdef ENGINE_M14
     sys8(W8_SYS_OUTPUT,0,0,3,m->size,((off/stride)<<32)|i);
#endif
     if(++missing<=24){
      print8("Unsupported import: ");print8(dll);print8("!");
      if(symbol)print8(symbol);else number8(ordinal);print8("\n");
     }
#ifdef ENGINE_M14
     if(driver_image1413)return UINT32_MAX;
     if(required13&&!reported13&&absent_import13==dll){
      dependency_failure1412(m->path,dll,0x8664,import_version13,126);
      reported13=1;
     }
#endif
    }else *(uint64_t*)rva141(m,(uint64_t)iat+(uint64_t)i*8,8)=(uint64_t)(uintptr_t)fn;
   }
  }if(!ended)fail8("The Windows import array is not terminated.");
#ifdef ENGINE_M14
  if(required13&&missing==missing_before13&&u64(rva141(m,lookup,8))&&pe8_module(dll))
   dependency_resolution1412(dll,0x8664,import_version13);
#endif
 }
 if(!terminated)fail8("The Windows import directory is not terminated.");
 if(missing||deferred>24){
  print8("Import totals: ");print8(m->name);print8(" checked=");number8(count);
  print8(" missing=");number8(missing);print8(" unavailable-on-call=");number8(deferred);
  print8(" (up to 24 names per category shown)\n");
 }
 if(missing)fail8("A required Windows function is not available yet.");
 return count;
}
static uint64_t address141(uint32_t size){uint64_t at=ARENA141;for(unsigned pass=0;pass<=MODULES141;++pass){unsigned overlap=0;for(unsigned i=0;i<MODULES141;++i){module141*m=modules141+i;if(!m->state)continue;uint64_t start=(uint64_t)(uintptr_t)m->base,end=start+((m->size+65535u)&~UINT64_C(65535))+65536;if(at<end&&start<at+size+65536){at=(end+65535)&~UINT64_C(65535);overlap=1;break;}}if(!overlap){if(at>=W8_HEAP||size+UINT64_C(65536)>W8_HEAP-at)break;return at;}}fail8("The Windows image address-space quota was reached.");}
#include "tls142.inc"
static void attach141(unsigned index){module141*m=modules141+index;if(!m->state||m->attached)return;m->attached=1;for(unsigned i=0;i<MODULES141;++i)if(m->dependencies&(UINT32_C(1)<<i))attach141(i);tls_notify_impl142(m,1);if(m->dll&&m->entry){if(!((int(MS*)(void*,unsigned,void*))(m->base+m->entry))(m->base,1,0))fail8("The Windows DLL rejected process attachment.");}m->sequence=++sequence141;}
#ifdef ENGINE_M14
/* Translate an RVA only when the requested bytes are present in a section. */
static int managed_file_offset1411(uint32_t rva,uint32_t bytes,
                                  const uint8_t sections[32][40],unsigned count,uint64_t *offset){
 for(unsigned i=0;i<count;++i){
  const uint8_t *section=sections[i];
  uint32_t base=u32(section+12),raw=u32(section+16);
  if(rva>=base&&range141(rva-base,bytes,raw)){
   *offset=(uint64_t)u32(section+20)+(rva-base);
   return 1;
  }
 }
 return 0;
}
static unsigned managed_image1411(int file,uint64_t length,uint32_t image_size,uint32_t rva,uint32_t bytes,
                              const uint8_t sections[32][40],unsigned count,unsigned entryless,unsigned dll,unsigned altered_search,unsigned *il_only){
 uint8_t header[72];
 if(!rva&&!bytes)return 0;
 if(!rva||bytes<sizeof(header))fail8("The Windows CLR directory is invalid.");
 uint64_t offset;
 if(!managed_file_offset1411(rva,bytes,sections,count,&offset))
  fail8("The Windows CLR directory is not backed by a file section.");
 read141(file,length,offset,header,sizeof(header));
 if(u32(header)<sizeof(header)||u32(header)>bytes||!u32(header+8)||!u32(header+12)||
    !range141(u32(header+8),u32(header+12),image_size))
  fail8("The Windows CLR header is invalid.");
 if(!inspect141&&entryless){
  uint32_t native_rva=u32(header+64),native_bytes=u32(header+68);
  if(altered_search&&!native_rva&&!native_bytes&&(u32(header+16)&0x13u)==1u){
   *il_only=1;
   return 0;
  }
  uint8_t signature[4];
  if(dll&&native_rva&&native_bytes>=16&&range141(native_rva,native_bytes,image_size)&&
     managed_file_offset1411(native_rva,native_bytes,sections,count,&offset)){
   read141(file,length,offset,signature,sizeof(signature));
   if(u32(signature)==0x00525452u)return 0;
  }
 }
 if(close8(file))fail8("The Windows image could not be closed.");
 if(!inspect141)return 1;
 print8("Inspection only: CLR header present. Use runtime configuration and activation evidence to identify the required runtime. No app code was executed.\n");
 exit8(0);
}
#endif

static const char *apply_relocations141(module141 *module,uint32_t rva,uint32_t size,uint64_t delta){
 if(!rva||!size)return "The Windows image has no usable relocation directory.";
 if(!range141(rva,size,module->size))return "The Windows relocation directory is outside its image.";
 for(uint32_t offset=0;offset<size;){
  const uint8_t *block=module->base+rva+offset;
  if(size-offset<8)return "The Windows relocation block is invalid.";
  uint32_t page=u32(block),bytes=u32(block+4);
  if(bytes<8||(bytes&1)||bytes>size-offset)return "The Windows relocation block is invalid.";
  for(uint32_t at=8;at<bytes;at+=2){
   unsigned item=u16(block+at),type=item>>12;
   if(!type)continue;
   if(type!=10)return "The Windows relocation type is unsupported.";
   uint64_t target=(uint64_t)page+(item&4095);
   if(!range141(target,8,module->size))return "The Windows relocation target is outside its image.";
   uint64_t value=u64(module->base+target)+delta;
   memcpy(module->base+target,&value,sizeof(value));
  }
  offset+=bytes;
 }
 return 0;
}
#ifdef ENGINE_M14
/* IMAGE_LOAD_CONFIG_DIRECTORY64, after relocation and before final W^X. */
static const char *driver_cookie1413(module141 *module,uint32_t rva,uint32_t bytes,
                                    const uint8_t sections[][40],unsigned number){
 enum { COOKIE_OFFSET=88, GUARD_FLAGS_OFFSET=144, GUARD_COOKIE_UNUSED=0x800 };
 const char *bad="Invalid Windows driver load configuration or security-cookie address.";
 if(!rva&&!bytes)return 0;
 if(!rva||bytes<4||!range141(rva,bytes,module->size))return bad;
 const uint8_t *config=module->base+rva;
 uint32_t size=u32(config);
 if(size<4||size>bytes)return bad;
 if(size<COOKIE_OFFSET+8)return 0;
 if(size>=GUARD_FLAGS_OFFSET+4&&(u32(config+GUARD_FLAGS_OFFSET)&GUARD_COOKIE_UNUSED))return 0;
 uint64_t address=u64(config+COOKIE_OFFSET);
 if(!address)return 0;
 const uint64_t base=(uintptr_t)module->base;
 if(address<base||(address&7)||!range141(address-base,8,module->size))return bad;
 uint64_t target=address-base;
 unsigned writable=0;
 for(unsigned i=0;i<number;i++){
  const uint8_t *section=sections[i];
  uint32_t start=u32(section+12),flags=u32(section+36);
  uint32_t raw=u32(section+16),span=u32(section+8);
  if(raw>span)span=raw;
  if((flags&0xe0000000u)==0xc0000000u&&target>=start&&range141(target-start,8,span)){
   writable=1;
   break;
  }
 }
 if(!writable)return bad;
 const uint64_t initial=UINT64_C(0x2b992ddfa232),mask=UINT64_C(0x0000ffffffffffff);
 for(unsigned attempt=0;attempt<8;attempt++){
  uint64_t cookie;
  if(!hardware_random8(&cookie,sizeof(cookie)))break;
  cookie&=mask;
  if(!cookie||cookie==initial)continue;
  memcpy(module->base+target,&cookie,sizeof(cookie));
  return 0;
 }
 return "Windows driver security-cookie initialization requires hardware randomness.";
}
static uint64_t discard_unstarted_driver141(module141 *module,unsigned *error,unsigned reason){
 if(sys8(W8_SYS_UNMAP,(uintptr_t)module->base,module->size,0,0,0))
  fail8("The rejected Windows driver could not be unmapped.");
 memset(module,0,sizeof(*module));
 --loading141;
 if(error)*error=reason;
 return 0;
}
#endif
#ifdef ENGINE_M14
__attribute__((minsize))
#endif
static uint64_t load141_with_search(const char*path,unsigned external,unsigned*error,unsigned flags){
 (void)error;
 const char*name=basename141(path);if(!leaf141(name)||len8(path)>=256)fail8("The Windows module path exceeds its bound.");
#ifdef ENGINE_M14
 const system_image36 *embedded=system_name36(name);
 if(embedded&&path!=embedded->path){if(error)*error=126;return 0;}
 if(!embedded&&modules141[0].state&&!dependency_path_owned141(path))return 0;
#endif
 for(unsigned i=0;i<MODULES141;++i)if(modules141[i].state&&!case8(modules141[i].name,name)){if(modules141[i].subsystem==W8_IMAGE_NATIVE_SUBSYSTEM1413){if(error)*error=193;return 0;}if(case8(modules141[i].path,path))fail8("A DLL with this name is already loaded from another folder.");if(external){if(modules141[i].references==UINT32_MAX)fail8("The Windows module reference quota was reached.");++modules141[i].references;}return (uint64_t)(uintptr_t)modules141[i].base;}
 unsigned index=0;while(index<MODULES141&&modules141[index].state)++index;if(index==MODULES141)fail8("The Windows module quota of 32 was reached.");
#ifdef ENGINE_M14
 if(dependency_path_owned141(path)){
  unsigned failure=dependency_check1412(path,flags);
  if(failure){
   print8("App dependency verification failed: ");print8(job8->product_root);
   print8(" image=");print8(name);print8(" error=");number8(failure);print8("\n");
   if(index&&error){*error=failure;return 0;}
   fail8("The app's declared Windows dependencies could not be verified.");
  }
 }
#endif
 w8_file_info info;
 int stat,file;
#ifdef ENGINE_M14
 if(embedded){
  info=(w8_file_info){.kind=1,.size=embedded->size};
  file=-2-(int)(embedded-builtin36);
 }else
#endif
 {
 stat=stat8(path,&info);
 if(stat||info.kind!=1||info.size<64||info.size>IMAGE141_LIMIT){
#ifdef ENGINE_M14
  if(driver_image1413&&error){*error=stat?2:193;return 0;}
#endif
  fail8("The Windows image cannot be read or exceeds the 32 MiB file quota.");
 }
 file=open8(path,0);
 if(file<0){
#ifdef ENGINE_M14
  if(driver_image1413&&error){*error=(unsigned)-file;return 0;}
#endif
  fail8("The Windows image could not be opened.");
 }
 }
 uint8_t dos[64],header[24],optional[512],sections[32][40];
 if(!read_exact141(file,info.size,0,dos,sizeof(dos)))
  return reject_unmapped_image141(file,error,"The Windows image is truncated or could not be read.");
 uint32_t offset=u32(dos+60);
 if(u16(dos)!=0x5a4d||!read_exact141(file,info.size,offset,header,sizeof(header))||u32(header)!=0x4550)
  return reject_unmapped_image141(file,error,"The Windows image does not have a valid PE signature.");
 unsigned pe32=u16(header+4)==0x014c;
 if(pe32&&!(index&&external&&(flags&8u)))
  return reject_unmapped_image141(file,error,"This image targets Windows x86. This runtime currently executes x64 code.");
 if(!pe32&&u16(header+4)!=0x8664)
  return reject_unmapped_image141(file,error,"This image uses an unsupported Windows processor architecture.");
 unsigned number=u16(header+6),options=u16(header+20);
 if(!number||number>32||options<(pe32?224u:240u)||options>sizeof(optional)||
    !read_exact141(file,info.size,(uint64_t)offset+24,optional,options))
  return reject_unmapped_image141(file,error,"The Windows image has an unsupported section/header count.");
 const uint8_t *directories=optional+(pe32?96:112);
 if(u16(optional)!=(pe32?0x10b:0x20b)||u32(directories-4)<16)
  return reject_unmapped_image141(file,error,"The Windows image has an unsupported PE header layout.");
 for(unsigned directory=0;directory<16;++directory){uint32_t rva=u32(directories+directory*8),bytes=u32(directories+4+directory*8);if(!rva&&bytes)return reject_unmapped_image141(file,error,"The Windows data directory has no address.");if(rva&&bytes&&!range141(rva,bytes,directory==4?info.size:u32(optional+56)))return reject_unmapped_image141(file,error,"The Windows data directory is outside its image or file.");}
 if(u16(optional+68)==W8_IMAGE_NATIVE_SUBSYSTEM1413){
  if(inspect141)print8("Native-subsystem Windows image: inspection only.\n");
#ifdef ENGINE_M14
  else if(driver_image1413){
   if(pe32||u32(directories+72)||u32(directories+104))
    return reject_unmapped_image141(file,error,"The driver runtime requires an AMD64 image without TLS or delayed imports.");
  }
#endif
  else{
   close8(file);
   if(index&&error){*error=193;return 0;}
   fail8("Native-subsystem Windows images require a driver runtime.");
  }
 }
 if(!inspect141&&index==0&&((u16(header+22)&0x2000)||(u16(optional+68)!=3&&u16(optional+68)!=2)))fail8("This Windows executable subsystem is not supported. The app was not started.");
#ifdef ENGINE_M14
 if(driver_image1413&&u16(optional+68)!=W8_IMAGE_NATIVE_SUBSYSTEM1413)
  return reject_unmapped_image141(file,error,"The driver runtime requires a native-subsystem image.");
#endif
 uint32_t size=u32(optional+56),headers=u32(optional+60),entry=u32(optional+16);if(!size||size>IMAGE141_LIMIT||headers>info.size||headers>size||headers<(uint64_t)offset+24+options+(uint64_t)number*40||entry>=size)return reject_unmapped_image141(file,error,"The Windows image size, headers or entry point are invalid.");
 if(!read_exact141(file,info.size,(uint64_t)offset+24+options,sections,number*40))
  return reject_unmapped_image141(file,error,"The Windows section table is truncated.");
 unsigned il_only=0;
#ifdef ENGINE_M14
 /* An app runtime may map entryless IL metadata or a ReadyToRun DLL. */
 unsigned entryless=index&&external&&!entry&&
                        !u32(directories+8)&&!u32(directories+72)&&!u32(directories+104);
 unsigned metadata_only=pe32&&!u32(directories+72);
 if(managed_image1411(file,info.size,size,u32(directories+112),u32(directories+116),
                      sections,number,entryless||metadata_only,!pe32&&(u16(header+22)&0x2000),
                      flags&8u,&il_only)){
  if(index&&error){*error=50;return 0;}
  fail8("This Windows image requires CLR activation, which is not available.");
 }
#endif
 if(pe32&&!il_only){
  if(close8(file))fail8("The Windows image could not be closed.");
  if(error)*error=193;
  return 0;
 }
 if(il_only)entry=0;
 uint32_t alignment=u32(optional+32);
 if(alignment<4096||(alignment&(alignment-1))||(!il_only&&alignment!=4096)||(size&(alignment-1)))
  return reject_unmapped_image141(file,error,"The Windows image has unsupported native section alignment.");
 uint32_t previous=(headers+4095u)&~4095u;
 for(unsigned i=0;i<number;++i){uint8_t*s=sections[i];uint32_t raw=u32(s+16),span=u32(s+8)>raw?u32(s+8):raw,rva=u32(s+12),flags=u32(s+36);if(!span)continue;if((rva&(alignment-1))||rva<previous||!range141(rva,span,size)||!range141(u32(s+20),raw,info.size)||((flags&0xa0000000u)==0xa0000000u))return reject_unmapped_image141(file,error,"The Windows image has overlapping, writable-executable or invalid sections.");previous=(rva+span+4095u)&~4095u;}
 uint64_t preferred=pe32?u32(optional+28):u64(optional+24);
 uint32_t reloc=u32(directories+40),reloc_size=u32(directories+44);
 uint64_t address;
 if(!il_only&&(!reloc||!reloc_size)){
  unsigned high=preferred>=ARENA141&&preferred<W8_HEAP&&size+UINT64_C(65536)<=W8_HEAP-preferred;
  unsigned low=0;
#ifdef ENGINE_M14
  low=!pe32&&w8_fixed_pe_range1412(preferred,size);
  high=high||(!pe32&&preferred>=W8_FIXED_HIGH_PE_BASE&&
              preferred<W8_FIXED_HIGH_PE_LIMIT&&size<=W8_FIXED_HIGH_PE_LIMIT-preferred);
#endif
  if((preferred&65535)||(!high&&!low))
   return reject_unmapped_image141(file,error,"The fixed Windows image base is outside the supported x64 address range.");
  address=preferred;
 }else address=address141(size);
 if(sys8(W8_SYS_RESERVE,address,size,3,0,0))fail8("The Windows image could not reserve its bounded address range.");
 module141*m=modules141+index;memset(m,0,sizeof(*m));m->base=(void*)(uintptr_t)address;m->size=size;m->entry=entry;m->state=1;m->dll=(u16(header+22)&0x2000)!=0;m->subsystem=u16(optional+68);m->references=external;if(module_generation144==UINT32_MAX)fail8("The Windows module generation quota was reached.");m->generation=++module_generation144;m->resources=u32(directories+16);m->resource_bytes=u32(directories+20);copy8(m->name,name,96);copy8(m->path,path,256);++loading141;
 uint32_t fingerprint=2166136261u;read141(file,info.size,0,m->base,headers);for(unsigned j=0;j<headers;++j)fingerprint=(fingerprint^m->base[j])*16777619u;
 for(unsigned i=0;i<number;++i){uint8_t*s=sections[i];uint32_t raw=u32(s+16),rva=u32(s+12);if(raw){read141(file,info.size,u32(s+20),m->base+rva,raw);for(unsigned j=0;j<raw;++j)fingerprint=(fingerprint^m->base[rva+j])*16777619u;}}
#ifdef ENGINE_M14
 if(embedded)m->pinned=1;
 else
#endif
  close8(file);
 print8(len8(path)>=sizeof("/System/Windows/Installer/")-1&&!memcmp(path,"/System/Windows/Installer/",sizeof("/System/Windows/Installer/")-1)?"Mapped Engacer service image: ":"Mapped PE image: ");print8(name);print8(" bytes=");number8(size);print8(" source-fnv32=");number8(fingerprint);print8("\n");
 print8("PE source path: ");print8(path);print8("\n");
 uint64_t delta=address-preferred;
 if(delta&&!il_only){
  const char *failure=apply_relocations141(m,reloc,reloc_size,delta);
  if(failure){
#ifdef ENGINE_M14
   if(driver_image1413)return discard_unstarted_driver141(m,error,193);
#endif
   fail8(failure);
  }
 }
 m->unwind_rva=il_only?0:u32(directories+24);m->unwind_bytes=il_only?0:u32(directories+28);if(m->unwind_bytes%12||m->unwind_bytes/12>262144)fail8("The Windows exception directory exceeds the supported table layout.");
 uint32_t unwind_end142=0;for(unsigned at=0;at<m->unwind_bytes;at+=12){uint8_t*function=rva141(m,(uint64_t)m->unwind_rva+at,12);uint32_t begin=u32(function),end=u32(function+4),data=u32(function+8);if(begin<unwind_end142||begin>=end||end>m->size||(data&3)||!range141(data,4,m->size))fail8("The Windows runtime-function table is not ordered or contains invalid ranges.");unwind_end142=end;}
 m->exports=il_only?0:u32(directories);m->export_size=il_only?0:u32(directories+4);if(m->exports)rva141(m,m->exports,m->export_size);else if(m->export_size)fail8("The Windows export directory has no address.");
 m->search_flags=flags&~8u;
 int old=parent141;parent141=(int)index;unsigned direct=il_only?0:imports141(m,u32(directories+8),u32(directories+12),0,!inspect141),delayed=il_only?0:imports141(m,u32(directories+104),u32(directories+108),1,0);parent141=old;
#ifdef ENGINE_M14
 if(direct==UINT32_MAX)return discard_unstarted_driver141(m,error,127);
 if(driver_image1413){
  const char *cookie_error=driver_cookie1413(m,u32(directories+80),u32(directories+84),sections,number);
  if(cookie_error){
   print8(cookie_error);print8("\n");
   return discard_unstarted_driver141(m,error,193);
  }
 }
#endif
 if(!inspect141&&!il_only)tls_prepare142(m,index,u32(directories+72),u32(directories+76));
 if(sys8(W8_SYS_PROTECT,address,size,1,0,0))fail8("The Windows image could not receive final read-only protection.");
 unsigned executable_entry=entry==0;for(unsigned i=0;i<number;++i){uint8_t*s=sections[i];uint32_t raw=u32(s+16),span=u32(s+8)>raw?u32(s+8):raw,rva=u32(s+12),flags=u32(s+36);if(!span)continue;unsigned permissions=il_only?1:(flags&0x20000000u)?5:(flags&0x80000000u)?3:1;if(entry>=rva&&(uint64_t)entry<rva+span&&(permissions&4))executable_entry=1;if(sys8(W8_SYS_PROTECT,address+rva,(span+4095u)&~4095u,permissions,0,0))fail8("The Windows section permissions could not be applied.");}
 if(!executable_entry)fail8("The Windows entry point is not in an executable section.");m->state=2;--loading141;
 if(inspect141){print8("Inspection only: direct imports=");number8(direct);print8(" delayed imports=");number8(delayed);print8(" static TLS=");number8(u32(directories+72)!=0);print8(". No app code was executed.\n");}
#ifdef ENGINE_M14
 else if(!loading141&&!driver_image1413)attach141(index);
#else
 else if(!loading141)attach141(index);
#endif
 return address;
}
static unsigned terminating142;
static unsigned default_dll_search1412;
#include "lifetime142.inc"
NORETURN void pe8_exit(unsigned code){
#ifdef ENGINE_M14
pe8_usb_close1413(0);
#endif
lock_enter142(&loader_lock142);sys8(W8_SYS_QUIESCE,code,0,0,0,0);
#ifdef ENGINE_M14
fls_thread_exit147();
#endif
pe8_shutdown();exit8(code);}
static uint64_t pe8_load_impl142(const char*path,unsigned*error){return terminating142?0:load141(path,1,error);}
static uint64_t pe8_named_impl142(const char*name,unsigned*error,unsigned flags){
 if(terminating142||!leaf141(name))return 0;uint64_t loaded=pe8_module(name);if(loaded)return load141(pe8_path(loaded),1,error);
 if(!flags)flags=default_dll_search1412;
 char folder[256],path[256];if(!modules141[0].state)return 0;copy8(folder,modules141[0].path,256);char*end=folder+len8(folder);while(end>folder&&end[-1]!='/')--end;if(end<=folder)return 0;end[-1]=0;
 if((!flags||(flags&0x200u))&&candidate141(folder,name,path))return load141_with_search(path,1,error,flags);
#ifdef ENGINE_M14
 if((!flags||(flags&0x400u))&&search_dir36[0]&&candidate141(search_dir36,name,path))
  return load141_with_search(path,1,error,flags);
 if(flags&0x400u){
  for(unsigned i=0;i<8;++i)
   if(dll_directories1411[i].cookie&&candidate141(dll_directories1411[i].path,name,path))
    return load141_with_search(path,1,error,flags);
 }
 if((!flags||(flags&0x800u))&&system_candidate141(name,path,0))return load141_with_search(path,1,error,flags);
#endif
 return 0;
}
static int pe8_release_impl142(uint64_t base){if(terminating142)return 0;int index=slot141(base);if(index<0)return 0;if(modules141[index].pinned)return 1;if(index==0||!modules141[index].references)return 0;--modules141[index].references;uint32_t reachable=1;for(unsigned i=1;i<MODULES141;++i)if(modules141[i].state&&(modules141[i].references||modules141[i].pinned))reachable|=UINT32_C(1)<<i;
 for(unsigned pass=0;pass<MODULES141;++pass){uint32_t next=reachable;for(unsigned i=0;i<MODULES141;++i)if(reachable&(UINT32_C(1)<<i))next|=modules141[i].dependencies;if(next==reachable)break;reachable=next;}
 for(unsigned pass=0;pass<MODULES141;++pass){int chosen=-1;for(unsigned i=1;i<MODULES141;++i)if(modules141[i].state&&!(reachable&(UINT32_C(1)<<i))&&(chosen<0||modules141[i].sequence>modules141[chosen].sequence))chosen=(int)i;if(chosen<0)break;module141*m=modules141+chosen;if(m->attached)tls_notify_impl142(m,0);if(m->attached&&m->dll&&m->entry)(void)((int(MS*)(void*,unsigned,void*))(m->base+m->entry))(m->base,0,0);tls_release_module142((unsigned)chosen);resource_release144((uint64_t)(uintptr_t)m->base);if(sys8(W8_SYS_UNMAP,(uint64_t)(uintptr_t)m->base,m->size,0,0,0))fail8("The Windows module could not be released.");for(unsigned i=0;i<MODULES141;++i)modules141[i].dependencies&=~(UINT32_C(1)<<chosen);memset(m,0,sizeof(*m));}return 1;
}
#ifdef ENGINE_M14
static unsigned driver_export_order1413[MODULES141];

static int32_t driver_export_start1413(module141 *owner,uint32_t *initialized){
 uint32_t pending=owner->dependencies&~*initialized;
 while(pending){
  unsigned index=(unsigned)__builtin_ctz(pending);
  uint32_t bit=UINT32_C(1)<<index;
  pending&=~bit;
  if(*initialized&bit)continue;
  module141 *provider=&modules141[index];
  int32_t status=driver_export_start1413(provider,initialized);
  if(status<0)return status;
  uint64_t base=(uintptr_t)provider->base;
  void *initialize=pe8_symbol_impl142(base,"DllInitialize",0);
  void *unload=pe8_symbol_impl142(base,"DllUnload",0);
  if(!driver_callback1413(provider,(uintptr_t)initialize)||!driver_callback1413(provider,(uintptr_t)unload))
   return (int32_t)0xc0000139u;
  static const WCHAR prefix[]=u"\\Registry\\Machine\\System\\CurrentControlSet\\Services\\";
  WCHAR path[sizeof(prefix)/sizeof(*prefix)+96];
  unsigned start=sizeof(prefix)/sizeof(*prefix)-1;
  memcpy(path,prefix,start*sizeof(*path));
  int units=utf8_to16(provider->name,path+start,96);
  if(units<=4)return (int32_t)0xc000000du;
  if(!case8(provider->name+len8(provider->name)-4,".sys"))units-=4;
  path[start+(unsigned)units]=0;
  wdm1413_unicode_string registry;
  driver_string_init1413(&registry,path);
  status=((int32_t(MS*)(wdm1413_unicode_string *))initialize)(&registry);
  if(status<0)return status;
  *initialized|=bit;
  driver_export_order1413[driver_export_count1413++]=index;
 }
 return 0;
}

static int32_t driver_export_stop1413(void){
 int32_t status=0;
 while(driver_export_count1413){
  module141 *provider=&modules141[driver_export_order1413[--driver_export_count1413]];
  void *unload=pe8_symbol_impl142((uintptr_t)provider->base,"DllUnload",0);
  int32_t result=((int32_t(MS*)(void))unload)();
  if(result<0)status=result;
 }
 return status;
}

/* Lifecycle callbacks share the request-origin and completion bookkeeping. */
static int32_t driver_file_dispatch1413(const module141 *module,wdm1413_driver_object *driver,
 wdm1413_device_object *device,wdm1413_file_object *file,unsigned major){
 uintptr_t callback=driver->major_function[major];
 if(!callback)return 0;
 if(!driver_callback1413(module,callback))return (int32_t)0xc000000du;
 wdm1413_io_stack stacks[2]={0};
 wdm1413_io_stack *stack=&stacks[device->stack_size-1];
 *stack=(wdm1413_io_stack){.major_function=(uint8_t)major,.device_object=(uintptr_t)device,
   .file_object=(uintptr_t)file};
 wdm1413_irp request={.type=6,.size=sizeof(request),.stack_count=device->stack_size,
  .current_location=device->stack_size,.requestor_mode=1,.current_stack=(uintptr_t)stack,
  .original_file_object=(uintptr_t)file};
 lock_enter142(&driver_request_lock1413);
 driver_completed1413=0;
 driver_request1413=&request;
 driver_requestor_pid1413=driver_current_pid1413();
 lock_leave142(&driver_request_lock1413);
 int32_t result=((int32_t(MS*)(wdm1413_device_object *,wdm1413_irp *))callback)(device,&request);
 lock_enter142(&driver_request_lock1413);
 unsigned completions=driver_completed1413;
 driver_request1413=0;
 driver_requestor_pid1413=0;
 lock_leave142(&driver_request_lock1413);
 if(result==0x103||(stack->control&1)||completions!=1||request.io_status.result.status!=result)
  return (int32_t)0xc000003eu;
 return result;
}

static unsigned driver_callback1413(const module141 *module,uint64_t address){
 uint64_t base=(uintptr_t)module->base;
 return address>=base&&address-base<module->size&&
        !sys8(W8_SYS_ACCESS,address,1,4,0,0);
}

static int32_t driver_dispatch_control1413(module141 *module,wdm1413_driver_object *driver,
                                           wdm1413_device_object *device,uint32_t code,
                                           void *buffer,void *transfer,uint32_t input_length,
                                           uint32_t output_length,uint32_t *written){
 const int32_t unsupported=(int32_t)0xc0000010u;
 int32_t status=unsupported;
 uint64_t dispatch=driver->major_function[14];
 if(!driver_callback1413(module,dispatch))
  return wdf_dispatch_control1413(code,buffer,transfer,input_length,output_length,written);
 if(code&3)return unsupported;
 wdm1413_io_stack stacks[2]={0};
 wdm1413_io_stack *stack=&stacks[device->stack_size-1];
 *stack=(wdm1413_io_stack){.major_function=14,.device_object=(uintptr_t)device,
   .file_object=(uintptr_t)driver_file1413,
   .parameters.device_control={.output_length=output_length,.input_length=input_length,.code=code}};
 wdm1413_irp request={.type=6,.size=sizeof(request),.stack_count=device->stack_size,
   .current_location=device->stack_size,.system_buffer=(uintptr_t)buffer,
   .current_stack=(uintptr_t)stack,.requestor_mode=1,
   .original_file_object=(uintptr_t)driver_file1413};
 lock_enter142(&driver_request_lock1413);
 driver_request1413=&request;
 driver_requestor_pid1413=(unsigned)sys8(W8_SYS_PROCESS_ID,UINT64_MAX,0,0,0,0);
 driver_completed1413=0;
 lock_leave142(&driver_request_lock1413);
 driver_work1413.module=module;
 driver_work1413.device=device;
 driver_work1413.owner=tid142();
 driver_config_boundary1413();
 int32_t result=((int32_t(MS*)(wdm1413_device_object *,wdm1413_irp *))(uintptr_t)dispatch)(device,&request);
 unsigned pending_ok=driver_work1413.thread&&(stack->control&1);
 if(result==0x103&&pending_ok){
  lock_enter142(&driver_request_lock1413);
  driver_pending_owner1413=tid142();
  lock_leave142(&driver_request_lock1413);
 }
 if(driver_work1413.thread)driver_worker_join1413(driver_work1413.thread);
 driver_feature_flush1413();
 if(driver_work1413.error)status=driver_work1413.error;
 lock_enter142(&driver_cancel_call_lock1413);
 memset(&driver_work1413,0,sizeof(driver_work1413));
 lock_enter142(&driver_request_lock1413);
 driver_request1413=0;
 driver_requestor_pid1413=0;
 driver_pending_owner1413=0;
 unsigned completions=driver_completed1413;
 lock_leave142(&driver_request_lock1413);
 lock_leave142(&driver_cancel_call_lock1413);
 driver_config_boundary1413();
 unsigned valid_completion=result==0x103?pending_ok:
    !(stack->control&1)&&result==request.io_status.result.status;
 if(status==unsupported&&valid_completion&&completions==1){
  status=request.io_status.result.status;
  if(status>=0&&status!=0x103){
   if(request.io_status.information>output_length)status=(int32_t)0xc000003eu;
   else *written=(uint32_t)request.io_status.information;
  }else if(status==0x103)status=unsupported;
 }
 return status;
}

typedef struct {
 uint64_t base;
 module141 *module;
 unsigned acquired,initialized,wdm_open;
 wdm1413_driver_object driver;
 wdm1413_device_object device,usb_pdo;
 wdm1413_file_object file;
 wdm1413_unicode_string registry;
 WCHAR service_path[192];
} driver_instance1413;

static int32_t driver_instance_open1413(driver_instance1413 *context,const char *path,
                                         unsigned device_type,unsigned require_usb){
 const int32_t invalid=(int32_t)0xc000000du,unsupported=(int32_t)0xc0000010u;
 lock_enter142(&loader_lock142);
 if(driver_active1413||terminating142||pe8_module(basename141(path))){
  lock_leave142(&loader_lock142);
  return invalid;
 }
 driver_active1413=driver_image1413=1;
 context->acquired=1;
 unsigned failure=0;
 context->base=load141(path,1,&failure);
 driver_image1413=0;
 lock_leave142(&loader_lock142);
 if(!context->base){
  switch(failure){
  case 2:return (int32_t)0xc0000034u;
  case 5:return (int32_t)0xc0000022u;
  case 127:return (int32_t)0xc0000139u;
  case 193:return (int32_t)0xc000007bu;
  default:return unsupported;
  }
 }
 int64_t usb_session=(int64_t)sys8(W8_SYS_USB_INTERFACE1413,W8_USB_INTERFACE_CURRENT1413,0,0,0,0);
 if(require_usb&&usb_session<=0)return (int32_t)0xc0000022u;
 wdm1413_driver_object *driver=&context->driver;
 wdm1413_device_object *device=&context->device;
 module141 *module=modules141+slot141(context->base);
 context->module=module;
 feature_module1413=module;
 copy8(driver_process_image1413,modules141[0].name,sizeof(driver_process_image1413));
 driver_config_refresh1413();
 *driver=(wdm1413_driver_object){.type=4,.size=sizeof(*driver),.driver_start=context->base,.driver_size=module->size};
 *device=(wdm1413_device_object){.type=3,.size=sizeof(*device),.driver_object=(uintptr_t)driver,
                              .stack_size=usb_session>0?2:1,.device_type=device_type};
 context->usb_pdo=(wdm1413_device_object){.type=3,.size=sizeof(context->usb_pdo),.stack_size=1,
                               .attached_device=(uintptr_t)device,.device_type=0x22};
 driver->device_object=(uintptr_t)device;
 lock_enter142(&driver_device_lock1413);
 driver_device1413=device;
 driver_usb_pdo1413=usb_session>0?&context->usb_pdo:0;
 driver_usb_session1413=usb_session>0?(uint64_t)usb_session:0;
 driver_device_refs1413=driver_usb_pdo_refs1413=driver_device_closing1413=0;
 driver_device_power1413=driver_usb_pdo_power1413=0;
 lock_leave142(&driver_device_lock1413);
 driver_wmi_open1413(module,driver);
 power_stopping1413=0;
 /* The service path is local to this app's driver lifetime. It is an
  * identity here; no host or shared registry handle leaves the loader. */
 static const WCHAR service_prefix[]=u"\\Registry\\Machine\\System\\CurrentControlSet\\Services\\";

 unsigned prefix=sizeof(service_prefix)/sizeof(*service_prefix)-1;
 memcpy(context->service_path,service_prefix,prefix*sizeof(*context->service_path));
 int units=utf8_to16(module->name,context->service_path+prefix,sizeof(context->service_path)/sizeof(*context->service_path)-prefix);
 unsigned name_bytes=len8(module->name);
 if(units>4&&name_bytes>4&&!case8(module->name+name_bytes-4,".sys"))units-=4;

 if(units>0){
  context->service_path[prefix+(unsigned)units]=0;
  driver_string_init1413(&context->registry,context->service_path);
 }
 wdf1413.driver=driver;
 driver_log_owner1413=driver;
 wdf1413.registry=&context->registry;
 uint64_t entry=context->base+module->entry;
 if(!module->entry||!driver_callback1413(module,entry))return unsupported;
 int32_t worker=executive_work_start1413();
 if(worker<0)return worker;
 uint32_t initialized_exports=0;
 int32_t exports=driver_export_start1413(module,&initialized_exports);
 if(exports<0)return exports;
 int32_t initialized=((int32_t(MS*)(wdm1413_driver_object *,wdm1413_unicode_string *))(uintptr_t)entry)
    (driver,&context->registry);
 print8("WDM DriverEntry ");print8(module->name);print8(" status=0x");
 static const char digits[]="0123456789abcdef";
 char status_text[9];
 for(unsigned i=0;i<8;++i)status_text[i]=digits[((uint32_t)initialized>>(28-4*i))&15];
 status_text[8]=0;print8(status_text);print8("\n");
 driver_feature_flush1413();
 if(initialized<0)return initialized;
 context->initialized=1;
 int32_t added=wdf_add_device1413();
 if(added<0)return added;
 context->file=(wdm1413_file_object){.type=5,.size=sizeof(context->file),.device_object=(uintptr_t)device};
 if(!driver->major_function[14]||wdf1413.file_config.size)return wdf_file_open1413(&context->file);
 driver_file1413=&context->file;
 added=driver_file_dispatch1413(module,driver,device,&context->file,0);
 context->wdm_open=added>=0;
 if(!context->wdm_open)driver_file1413=0;
 return added;
}

static int32_t driver_instance_close1413(driver_instance1413 *context){
 if(!context->acquired)return 0;
 context->acquired=0;
 int32_t status=0;
 module141 *module=context->module;
 wdm1413_driver_object *driver=&context->driver;
 wdm1413_device_object *device=&context->device;
 if(module){
  power_stop1413();
  pofx_stop1413();
  if(context->initialized){
   driver_refresh_relations1413();
   if(context->wdm_open){
    int32_t cleanup=driver_file_dispatch1413(module,driver,device,&context->file,18);
    int32_t close=driver_file_dispatch1413(module,driver,device,&context->file,2);
    driver_file1413=0;
    status=cleanup<0?cleanup:close;
   }
   wdf_file_close1413();
   driver_refresh_relations1413();
   lock_enter142(&driver_device_lock1413);
   driver_device_closing1413=1;
   unsigned retained=driver_device_refs1413||driver_usb_pdo_refs1413;
   lock_leave142(&driver_device_lock1413);
   if(retained)fail8("Private WDM device still referenced before unload.");
   driver_dpc_stop1413();
   executive_work_stop1413();
   wdf_unload1413();
   if(driver_callback1413(module,driver->driver_unload))
    ((void(MS*)(wdm1413_driver_object *))(uintptr_t)driver->driver_unload)(driver);
  }
  executive_timer_stop_all1413();
  driver_dpc_stop1413();
  executive_work_stop1413();
  memset(&executive_work1413,0,sizeof(executive_work1413));
  int32_t exports=driver_export_stop1413();
  if(status>=0&&exports<0)status=exports;
  lock_enter142(&driver_device_lock1413);
  unsigned retained=driver_device_refs1413||driver_usb_pdo_refs1413;
  for(unsigned i=0;i<8;i++)retained|=driver_child_refs1413[i]!=0||driver_child_lower1413[i]!=0;
  driver_device1413=driver_usb_pdo1413=0;
  driver_usb_session1413=0;
  lock_leave142(&driver_device_lock1413);
  if(retained)fail8("Private WDM device still referenced at teardown.");
  lock_enter142(&wpp_lock1413);
  wpp_clear1413();
  lock_leave142(&wpp_lock1413);
  wdf_revoke1413();
  memset(&wdf1413,0,sizeof(wdf1413));
  driver_wmi_close1413();
  memset(power_callbacks1413,0,sizeof(power_callbacks1413));
  memset(&pofx1413,0,sizeof(pofx1413));
 }
 lock_enter142(&loader_lock142);
 driver_events_close1413();
 driver_etw_close1413();
 driver_token_refs1413=0;
 memset(driver_process_image1413,0,sizeof(driver_process_image1413));
 driver_config_close1413();
 wdm_registry_close_all1413();
 driver_feature_close1413();
 lock_enter142(&driver_interfaces_lock1413);
 if(driver_interfaces1413)free8(driver_interfaces1413);
 driver_interfaces1413=0;
 lock_leave142(&driver_interfaces_lock1413);
 driver_mdls_close1413();
 memset(driver_children1413,0,sizeof(driver_children1413));
 driver_bus_refresh1413=driver_bus_children1413=0;
 memset(driver_extensions1413,0,sizeof(driver_extensions1413));
 driver_pool_close1413();
 if(context->base)pe8_release_impl142(context->base);
 while(driver_export_mapped1413){
  unsigned index=(unsigned)__builtin_ctz(driver_export_mapped1413);
  driver_export_mapped1413&=~(UINT32_C(1)<<index);
  pe8_release_impl142((uintptr_t)modules141[index].base);
 }
 executive_work1413.requested=0;
 driver_log_owner1413=0;
 driver_active1413=0;
 lock_leave142(&loader_lock142);
 return status;
}

static lock142 usb_file_lock1413,usb_file_request_lock1413;
static struct {
 uint64_t handle,owner;
 const void *overlapped;
} usb_file_request1413;
static struct {
 driver_instance1413 *instance;
 uint64_t session;
 unsigned access,mode;
 char path[256];
 WCHAR name[40];
} usb_file1413;

static struct {
 uint64_t device;
 char path[256];
 WCHAR name[56];
} usb_discovered1413[8];

static const WCHAR usb_discovered_prefix1413[]=u"\\?\EngacerUsb#";

unsigned pe8_usb_discovered_link1413(const char *path,uint64_t device,WCHAR *name,unsigned capacity){
 static const WCHAR digits[]=u"0123456789abcdef";
 unsigned prefix=sizeof(usb_discovered_prefix1413)/sizeof(*name)-1;
 unsigned units=prefix+33;
 if(capacity<units||!dependency_path_owned141(path)||!modules141[0].state||inspect141)return 0;
 uint64_t install=sys8(W8_SYS_INFO,W8_INFO_INSTALL_GENERATION1412,0,0,0,0);
 if(!install)return 0;
 unsigned index=(unsigned)(device&127);
 if(!index||index>sizeof(usb_discovered1413)/sizeof(*usb_discovered1413))return 0;
 --index;
 lock_enter142(&usb_file_lock1413);
 memcpy(name,usb_discovered_prefix1413,prefix*sizeof(*name));
 for(unsigned i=0;i<16;++i){
  name[prefix+i]=digits[(install>>(60-4*i))&15u];
  name[prefix+16+i]=digits[(device>>(60-4*i))&15u];
 }
 name[units-1]=0;
 usb_discovered1413[index].device=device;
 copy8(usb_discovered1413[index].path,path,sizeof(usb_discovered1413[index].path));
 memcpy(usb_discovered1413[index].name,name,units*sizeof(*name));
 lock_leave142(&usb_file_lock1413);
 return units;
}

static uint64_t usb_current_session1413(void){
 int64_t session=(int64_t)sys8(W8_SYS_USB_INTERFACE1413,W8_USB_INTERFACE_CURRENT1413,0,0,0,0);
 return session>0?(uint64_t)session:0;
}

unsigned pe8_usb_publish1413(const char *path,WCHAR *name,unsigned capacity){
 static const WCHAR prefix[]=u"\\?\EngacerUsbSession#";
 static const WCHAR digits[]=u"0123456789abcdef";
 unsigned prefix_units=sizeof(prefix)/sizeof(*prefix)-1;
 unsigned units=prefix_units+16+1;
 if(capacity<units)return 122;
 if(!dependency_path_owned141(path)||!modules141[0].state||inspect141)return 5;
 uint64_t session=usb_current_session1413();
 if(!session)return 6;
 lock_enter142(&usb_file_lock1413);
 unsigned error=0;
 if(usb_file1413.instance)error=170;
 else{
  usb_file1413.session=session;
  copy8(usb_file1413.path,path,sizeof(usb_file1413.path));
  memcpy(usb_file1413.name,prefix,prefix_units*sizeof(*prefix));
  for(unsigned i=0;i<16;++i)
   usb_file1413.name[prefix_units+i]=digits[(session>>(60-4*i))&15u];
  usb_file1413.name[units-1]=0;
  memcpy(name,usb_file1413.name,units*sizeof(*name));
 }
 lock_leave142(&usb_file_lock1413);
 return error;
}

int64_t pe8_usb_open1413(const WCHAR *name,unsigned access,unsigned creation,unsigned flags,unsigned inherit){
 static const WCHAR explicit_prefix[]=u"\\?\EngacerUsbSession#";
 const WCHAR *prefix=explicit_prefix;
 unsigned digits=16,units=sizeof(explicit_prefix)/sizeof(*prefix)-1;
 if(!name)return 0;
 if(!sys8(W8_SYS_ACCESS,(uintptr_t)name,sizeof(usb_discovered_prefix1413)-2,1,0,0)&&
    !memcmp(name,usb_discovered_prefix1413,sizeof(usb_discovered_prefix1413)-2)){
  prefix=usb_discovered_prefix1413;
  units=sizeof(usb_discovered_prefix1413)/sizeof(*prefix)-1;
  digits=32;
 }
 for(unsigned i=0;i<units;++i){
  if(sys8(W8_SYS_ACCESS,(uintptr_t)(name+i),sizeof(*name),1,0,0)||name[i]!=prefix[i])return 0;
 }
 for(unsigned i=0;i<digits;++i){
  if(sys8(W8_SYS_ACCESS,(uintptr_t)(name+units+i),sizeof(*name),1,0,0))return -998;
  if(!name[units+i])return -2;
 }
 if(sys8(W8_SYS_ACCESS,(uintptr_t)(name+units+digits),sizeof(*name),1,0,0))return -998;
 if(name[units+digits])return -2;
 if(inherit||creation!=3||(flags&~0x40000080u))return -50;
 lock_enter142(&usb_file_lock1413);
 unsigned bytes=(units+digits+1)*sizeof(*name);
 const char *path=0;
 uint64_t device=0;
 if(digits==32){
  for(unsigned i=0;i<sizeof(usb_discovered1413)/sizeof(*usb_discovered1413);++i){
   if(usb_discovered1413[i].device&&!memcmp(usb_discovered1413[i].name,name,bytes)){
    device=usb_discovered1413[i].device;
    path=usb_discovered1413[i].path;
    break;
   }
  }
 }else if(usb_file1413.session&&!memcmp(usb_file1413.name,name,bytes))path=usb_file1413.path;
 int64_t result=-2;
 if(path){
  if(usb_file1413.instance)result=-32;
  else{
   int64_t session=device?(int64_t)sys8(W8_SYS_USB_INTERFACE1413,W8_USB_INTERFACE_OPEN1413,device,0,0,0):
                          (int64_t)usb_current_session1413();
   if(session<=0||(!device&&(uint64_t)session!=usb_file1413.session))result=session<0?session:-6;
   else{
    driver_instance1413 *instance=calloc8(1,sizeof(*instance));
    if(!instance)result=-8;
    else{
     int32_t status=driver_instance_open1413(instance,path,0x350,1);
     if(status<0){
      driver_instance_close1413(instance);
      free8(instance);
      result=-(int64_t)(status==(int32_t)0xc0000139u?127:status==(int32_t)0xc0000034u?2:31);
     }else{
      usb_file1413.instance=instance;
      usb_file1413.session=(uint64_t)session;
      usb_file1413.access=access;
      usb_file1413.mode=(flags&0x40000000u)?0:0x20;
      result=session;
     }
    }
    if(device&&result<0)sys8(W8_SYS_USB_INTERFACE1413,W8_USB_INTERFACE_CLOSE1413,(uint64_t)session,0,0,0);
   }
  }
 }
 lock_leave142(&usb_file_lock1413);
 return result;
}

int64_t pe8_usb_query_file1413(uint64_t handle){
 lock_enter142(&usb_file_lock1413);
 int64_t mode=usb_file1413.instance&&usb_file1413.session==handle&&
              handle==usb_current_session1413()?(int64_t)usb_file1413.mode:-6;
 lock_leave142(&usb_file_lock1413);
 return mode;
}

int pe8_usb_close1413(uint64_t handle){
 lock_enter142(&usb_file_lock1413);
 int result=0;
 if(usb_file1413.instance&&(!handle||handle==usb_file1413.session)){
  wdf1413.file.owner=tid142();
  __atomic_store_n(&wdf1413.thread,wdf1413.file.owner,__ATOMIC_RELEASE);
  driver_instance_close1413(usb_file1413.instance);
  free8(usb_file1413.instance);
  sys8(W8_SYS_USB_INTERFACE1413,W8_USB_INTERFACE_CLOSE1413,usb_file1413.session,0,0,0);
  memset(&usb_file1413,0,sizeof(usb_file1413));
  result=1;
 }
 lock_leave142(&usb_file_lock1413);
 return result;
}

unsigned pe8_usb_cancel1413(uint64_t handle,const void *overlapped){
 lock_enter142(&usb_file_request_lock1413);
 uint64_t owner=usb_file_request1413.owner;
 unsigned cancelled=usb_file_request1413.handle==handle&&owner&&
                    (!overlapped||overlapped==usb_file_request1413.overlapped)&&
                    __atomic_compare_exchange_n(&driver_wdf_cancel_owner1413,&owner,
                       WDF_CANCEL_SIGNALED1413|owner,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);
 lock_leave142(&usb_file_request_lock1413);
 return cancelled;
}

int32_t pe8_usb_control1413(uint64_t handle,uint32_t code,void *buffer,void *transfer,
                           uint32_t input_length,uint32_t output_length,uint32_t *written,
                           const void *overlapped){
 lock_enter142(&usb_file_lock1413);
 driver_instance1413 *instance=usb_file1413.instance;
 int32_t status=(int32_t)0xc0000008u;
 if(instance&&usb_file1413.session==handle&&handle==usb_current_session1413()){
  unsigned required=(code>>14)&3;
  if(required&~usb_file1413.access)status=(int32_t)0xc0000022u;
  else{
   wdf1413.file.owner=tid142();
   uint64_t previous_thread=__atomic_exchange_n(&wdf1413.thread,wdf1413.file.owner,__ATOMIC_ACQ_REL);
   lock_enter142(&usb_file_request_lock1413);
   usb_file_request1413.handle=handle;
   usb_file_request1413.owner=wdf1413.file.owner;
   usb_file_request1413.overlapped=overlapped;
   lock_leave142(&usb_file_request_lock1413);
   status=driver_dispatch_control1413(instance->module,&instance->driver,&instance->device,
                                      code,buffer,transfer,input_length,output_length,written);
   lock_enter142(&usb_file_request_lock1413);
   memset(&usb_file_request1413,0,sizeof(usb_file_request1413));
   lock_leave142(&usb_file_request_lock1413);
   __atomic_store_n(&wdf1413.thread,previous_thread,__ATOMIC_RELEASE);
  }
 }
 lock_leave142(&usb_file_lock1413);
 return status;
}

int32_t pe8_driver_control1413(const char *path,uint32_t code,void *buffer,void *transfer,
                               uint32_t input_length,uint32_t output_length,uint32_t *written){
 const int32_t invalid=(int32_t)0xc000000du;
 /* FILE_DEVICE_USBEX WinUSB interface, descriptor and bulk controls. */
 unsigned usb_control=code==0x0350c068u||code==0x0350c004u||
                      code==0x0350401eu||code==0x03508021u;
 if(!dependency_path_owned141(path)||!modules141[0].state||inspect141||
    (!usb_control&&(!(code&0x80000000u)||(code&3))))return invalid;
 if(usb_control&&(int64_t)sys8(W8_SYS_USB_INTERFACE1413,W8_USB_INTERFACE_CURRENT1413,0,0,0,0)<=0)
  return (int32_t)0xc0000022u;
 driver_instance1413 context={0};
 int32_t status=driver_instance_open1413(&context,path,code>>16,usb_control);
 if(status>=0)
  status=driver_dispatch_control1413(context.module,&context.driver,&context.device,code,buffer,transfer,
                                     input_length,output_length,written);
 int32_t closed=driver_instance_close1413(&context);
 if(status>=0&&closed<0){*written=0;return closed;}
 return status;
}
#endif

void pe8_inspect(const char*path){
#ifdef ENGINE_M14
 uint32_t map[4];
 int64_t status=(int64_t)sys8(W8_SYS_PE32_INSPECT20,(uintptr_t)map,0,0,0,0);
 if(status<0){
  if(status==-8)fail8("Insufficient resources for an isolated PE32 inspection.");
  if(status==-127)fail8("PE32 import table invalid or unsupported.");
  fail8("PE32 image layout or relocation invalid or unsupported. No program started.");
 }
 if(status==1){
  print8("PE32 mapped in an isolated address space. No program started.\n");
  print8("Base: ");number8(map[0]);print8("  Image bytes: ");number8(map[1]);
  print8("  Sections: ");number8(map[2]);print8("  Entry RVA: ");number8(map[3]);print8("\n");
  exit8(0);
 }
#endif
 inspect141=1;pe8_load(path,0);uint64_t values[4];if(sys8(W8_SYS_VMINFO,(uint64_t)values,0,0,0,0))fail8("The Windows memory observation could not be read.");print8("Memory pages: reserved=");number8(values[0]);print8(" owned=");number8(values[1]);print8(" demand-commits=");number8(values[2]);print8(" physical-quota=");number8(values[3]);print8("\nMapping inspection completed. Running this app is a separate compatibility test.\n");exit8(0);}
static void process_image_register148(const char*path){
#ifdef ENGINE_M14
 if((int64_t)sys8(W8_SYS_PROCESSES148,(uint64_t)(uintptr_t)path,1,0,0,0)<0)fail8("The executable process identity could not be registered.");
#else
 (void)path;
#endif
}
void pe8_run(const char*path,const char*arguments){(void)arguments;uint64_t base=pe8_load(path,0);module141*m=modules141;if(m->dll||(m->subsystem!=3&&m->subsystem!=2))fail8("This Windows executable subsystem is not supported. The app was not started.");process_image_register148(path);print8(equal8(path,"/System/Windows/Installer/msiexec.exe")?"Running the native Engacer MSI service in a protected process.\n\n":"Running the Windows executable in a protected process.\n\n");((void(MS*)(void))(uintptr_t)(base+m->entry))();pe8_exit(0);}

uint64_t pe8_load(const char*path,unsigned*error){lock_enter142(&loader_lock142);uint64_t result=pe8_load_impl142(path,error);lock_leave142(&loader_lock142);return result;}
uint64_t pe8_load_search1411(const char *path,unsigned *error,unsigned flags){
 lock_enter142(&loader_lock142);
 if(!flags)flags=default_dll_search1412;
 uint64_t result=terminating142?0:load141_with_search(path,1,error,flags);
 lock_leave142(&loader_lock142);
 return result;
}
#ifdef ENGINE_M14
void pe8_set_default_search1412(unsigned flags){
 lock_enter142(&loader_lock142);
 default_dll_search1412=flags;
 lock_leave142(&loader_lock142);
}
#endif
uint64_t pe8_named(const char*name,unsigned*error,unsigned flags){lock_enter142(&loader_lock142);uint64_t result=pe8_named_impl142(name,error,flags);lock_leave142(&loader_lock142);return result;}
unsigned pe8_module_handle1411(const char *name,uint64_t address,unsigned flags,
                               int full_path,uint64_t *out){
 lock_enter142(&loader_lock142);
 unsigned error=126;
 for(unsigned i=0;i<MODULES141;++i){
  module141 *module=modules141+i;
  if(!module->state||module->subsystem==W8_IMAGE_NATIVE_SUBSYSTEM1413)continue;
  uint64_t base=(uintptr_t)module->base;
  int match=(flags&4)?address>=base&&address-base<module->size:
            name?!case8(name,full_path?module->path:module->name):i==0;
  if(!match)continue;
  if(!(flags&2)&&!(flags&1)&&i&&module->references==UINT32_MAX){error=8;break;}
  if(flags&1)module->pinned=1;
  else if(!(flags&2)&&i)++module->references;
  *out=base;
  error=0;
  break;
 }
 lock_leave142(&loader_lock142);
 return error;
}
#ifdef ENGINE_M14
static const uint8_t *symbol_bytes36(module141 *m,unsigned offset,uint64_t length){
 if(!offset||offset>=m->size||length>m->size-offset||
    sys8(W8_SYS_ACCESS,(uintptr_t)m->base+offset,length,1,0,0))return 0;
 return (const uint8_t *)m->base+offset;
}
static unsigned nearest_export36(module141 *m,uint64_t address,uint64_t *symbol,
                                  char *out,unsigned capacity,unsigned *length){
 if(m->export_size<40)return 126;
 const uint8_t *header=symbol_bytes36(m,m->exports,40);
 if(!header)return 193;
 unsigned count=u32(header+20),names=u32(header+24);
 if(!count||!names)return 126;
 const uint8_t *entries=symbol_bytes36(m,u32(header+28),(uint64_t)count*4);
 const uint8_t *strings=symbol_bytes36(m,u32(header+32),(uint64_t)names*4);
 const uint8_t *ordinals=symbol_bytes36(m,u32(header+36),(uint64_t)names*2);
 if(!entries||!strings||!ordinals)return 193;
 uint64_t relative=address-(uintptr_t)m->base;
 unsigned best=0,rva=0;
 for(unsigned i=0;i<names;i++){
  unsigned ordinal=u16(ordinals+i*2);
  if(ordinal>=count)return 193;
  unsigned pos=u32(entries+ordinal*4);
  if(!pos||pos>relative||pos<=best||(pos>=m->exports&&pos-m->exports<m->export_size))continue;
  best=pos;rva=u32(strings+i*4);
 }
 if(!best)return 126;
 if(!rva||rva>=m->size)return 193;
 unsigned n=0;
 while(n<m->size-rva){
  const uint8_t *b=symbol_bytes36(m,rva+n,1);
  if(!b)return 193;
  if(!*b){
   if(!n)return 193;
   if(n>=capacity)return 122;
   memcpy(out,m->base+rva,n+1);
   *length=n;*symbol=(uintptr_t)m->base+best;
   return 0;
  }
  ++n;
 }
 return 193;
}
unsigned pe8_export_name36(uint64_t address,uint64_t *base,uint64_t *symbol,
                           char *out,unsigned capacity,unsigned *length){
 lock_enter142(&loader_lock142);
 unsigned error=126;
 for(unsigned i=0;i<MODULES141;++i){
  module141 *m=modules141+i;
  if(m->state!=2||m->subsystem==W8_IMAGE_NATIVE_SUBSYSTEM1413||
     address<(uintptr_t)m->base||address-(uintptr_t)m->base>=m->size)continue;
  *base=(uintptr_t)m->base;
  error=nearest_export36(m,address,symbol,out,capacity,length);
  break;
 }
 lock_leave142(&loader_lock142);
 return error;
}
#endif
unsigned pe8_disable_thread_notifications(uint64_t base){
 lock_enter142(&loader_lock142);
 int index=slot141(base);
 unsigned error=6;
 if(index>=0&&modules141[index].dll){
  module141*m=modules141+index;
  error=87;
  if(!m->tls_present){m->skip_thread_notifications=1;error=0;}
 }
 lock_leave142(&loader_lock142);
 return error;
}
int pe8_release(uint64_t base){
 lock_enter142(&loader_lock142);
 int index=slot141(base);
 int result=index>=0&&modules141[index].subsystem!=W8_IMAGE_NATIVE_SUBSYSTEM1413&&
            pe8_release_impl142(base);
 lock_leave142(&loader_lock142);
 return result;
}

void*pe8_import(const char*dll,const char*name,unsigned ordinal){lock_enter142(&loader_lock142);void*result=pe8_import_impl142(dll,name,ordinal);lock_leave142(&loader_lock142);return result;}
void*pe8_symbol(uint64_t base,const char*name,unsigned ordinal){lock_enter142(&loader_lock142);void*result=pe8_symbol_impl142(base,name,ordinal);lock_leave142(&loader_lock142);return result;}

#include "unwind142.inc"

int64_t pe8_query_memory1411(uint64_t address,uint64_t out){
 lock_enter142(&loader_lock142);
 module141 *module=unwind_image142(address);
 uint64_t base=module?(uint64_t)(uintptr_t)module->base:0;
 int64_t status=(int64_t)sys8(W8_SYS_VM_QUERY1411,address,base,base?base+module->size:0,
                              out,base?0x1000080u:0);
 lock_leave142(&loader_lock142);
 return status;
}

/* The loader lock keeps the matching image alive across the atomic kernel change. */
int64_t pe8_protect145(uint64_t address,uint64_t bytes,unsigned permissions,uint64_t old){
 lock_enter142(&loader_lock142);int64_t result=permissions==11?-50:-487;
 for(unsigned n=0;n<MODULES141;++n){module141*m=modules141+n;uint64_t base=(uint64_t)(uintptr_t)m->base;if(m->state>=2&&address>=base&&address-base<m->size&&bytes<=m->size-(address-base)){result=(int64_t)sys8(W8_SYS_PAGE145,address,bytes,permissions,old,0);break;}}
 lock_leave142(&loader_lock142);return result;
}
