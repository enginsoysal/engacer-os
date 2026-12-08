/* Private device controls are delivered on the owning thread. */
typedef struct {
 uint32_t size,dispatch,power;
 uint8_t allow_zero,is_default;
 uintptr_t otherwise,read,write,control,internal,stop,resume,canceled;
 uint32_t presented;
 uintptr_t driver;
} wdf1413_queue_config;
_Static_assert(sizeof(wdf1413_queue_config)==96,"KMDF queue configuration layout");

typedef struct {
 void *input_buffer,*output_buffer;
 uint32_t input,output;
 uint64_t information,queue,next,input_memory,output_memory;
 wdf1413_transfer transfer;
 uint64_t pending_transfer;
 uintptr_t cancel_routine;
 unsigned cancelled;
 unsigned completions,stopping,acknowledged,driver_refs;
 int32_t status;
} wdf1413_control;

static wdf1413_control *wdf_control1413;
static void wdf_usb_drain_transfer1413(void);

static int32_t MS wdf_queue_create1413(wdf1413_globals *globals,uint64_t device,
 const wdf1413_queue_config *config,const wdf1413_object_attributes *attributes,uint64_t *result){
 if(!wdf_object_scope1413(globals)||!device||device!=wdf1413.device_handle||
    !interface_access1413(config,sizeof(*config),1)||config->size!=sizeof(*config)||
    (result&&!interface_access1413(result,sizeof(*result),2)))return wdf_invalid1413;
 if(result)*result=0;
 wdf1413_queue_config local=*config;
 if(local.driver||local.power>2||local.allow_zero>1||local.is_default>1)return wdf_invalid1413;
 if(local.dispatch<1||local.dispatch>2||
    local.canceled||
    (local.dispatch==1&&local.presented))return wdf_unsupported1413;
 if(local.is_default&&wdf_object_find1413(wdf1413.default_queue))return (int32_t)0xc0000035u;
 uintptr_t callbacks[]={local.otherwise,local.read,local.write,local.control,local.internal,local.stop,local.resume};
 for(unsigned i=0;i<sizeof(callbacks)/sizeof(*callbacks);i++)
  if(callbacks[i]&&!driver_callback1413(feature_module1413,callbacks[i]))return wdf_invalid1413;
 wdf1413_object_attributes owned={.size=sizeof(owned),.execution=1,.synchronization=1};
 if(attributes){
  if(!interface_access1413(attributes,sizeof(*attributes),1))return wdf_invalid1413;
  owned=*attributes;
  if(owned.parent&&owned.parent!=device)return wdf_invalid1413;
 }
 owned.parent=device;
 uint64_t queue=0;
 int32_t status=wdf_object_make1413(globals,&owned,&queue,WDF_OBJECT_QUEUE1413);
 if(status<0)return status;
 wdf_object1413 *object=wdf_object_find1413(queue);
 object->queue.otherwise=local.otherwise;
 object->queue.read=local.read;
 object->queue.write=local.write;
 object->queue.control=local.control;
 object->queue.internal=local.internal;
 object->queue.stop=local.stop;
 object->queue.resume=local.resume;
 object->queue.power_managed=local.power!=0;
 if(local.is_default)wdf1413.default_queue=queue;
 if(result)*result=queue;
 return 0;
}

static wdf_object1413 *wdf_live_queue1413(uint64_t handle){
 wdf_object1413 *queue=wdf_object_find1413(handle);
 return queue&&queue->kind==WDF_OBJECT_QUEUE1413&&!queue->closing?queue:0;
}

static unsigned MS wdf_queue_state1413(wdf1413_globals *globals,uint64_t handle,
                                          unsigned *queued,unsigned *delivered){
 if(!wdf_object_scope1413(globals))return 0;
 wdf_object1413 *queue=wdf_live_queue1413(handle);
 if(!queue||(queued&&!interface_access1413(queued,sizeof(*queued),2))||
    (delivered&&!interface_access1413(delivered,sizeof(*delivered),2)))return 0;
 const wdf1413_control *control=wdf_control1413;
 unsigned pending=control&&!control->completions&&control->next==handle;
 unsigned active=control&&!control->completions&&!control->next&&control->queue==handle;
 if(queued)*queued=pending;
 if(delivered)*delivered=active;
 enum {accept=1,dispatch=2,empty=4,no_driver_requests=8,pnp_held=16};
 return (queue->queue.purged?0:accept)|(queue->queue.purged||queue->queue.stopped?0:dispatch)|
        (pending?0:empty)|(active?0:no_driver_requests)|
        (queue->queue.power_managed&&!wdf1413.in_d0?pnp_held:0);
}

static void MS wdf_queue_start1413(wdf1413_globals *globals,uint64_t handle){
 if(!wdf_object_scope1413(globals))return;
 wdf_object1413 *queue=wdf_live_queue1413(handle);
 if(queue)queue->queue.purged=queue->queue.stopped=0;
}

static void wdf_queue_notify_stopped1413(uint64_t handle){
 wdf_object1413 *queue=wdf_live_queue1413(handle);
 if(!queue||!queue->queue.stop_complete)return;
 uintptr_t complete=queue->queue.stop_complete;
 uintptr_t context=queue->queue.stop_context;
 queue->queue.stop_complete=queue->queue.stop_context=0;
 ((void(MS*)(uint64_t,uintptr_t))complete)(handle,context);
}

static void MS wdf_queue_stop1413(wdf1413_globals *globals,uint64_t handle,
                                 uintptr_t complete,uintptr_t context){
 if(!wdf_object_scope1413(globals))return;
 wdf_object1413 *queue=wdf_live_queue1413(handle);
 if(!queue)return;
 if(complete&&!driver_callback1413(feature_module1413,complete))
  fail8("Invalid private WDF queue state callback.");
 if(queue->queue.stop_complete)
  fail8("Private WDF queue already has a stop callback.");
 queue->queue.stopped=1;
 queue->queue.stop_complete=complete;
 queue->queue.stop_context=context;
 const wdf1413_control *control=wdf_control1413;
 if(!control||control->queue!=handle||control->completions||control->next)
  wdf_queue_notify_stopped1413(handle);
}

static void MS wdf_queue_purge1413(wdf1413_globals *globals,uint64_t handle){
 if(!wdf_object_scope1413(globals))return;
 wdf_object1413 *queue=wdf_live_queue1413(handle);
 if(!queue)return;
 wdf1413_control *control=wdf_control1413;
 if(control&&control->queue==handle&&!control->completions&&!control->next)
  fail8("Private WDF queue cannot synchronously purge its own active request.");
 queue->queue.purged=1;
 if(control&&control->next==handle&&!control->completions){
  control->next=0;
  control->completions=1;
  control->status=(int32_t)0xc0000120u;
 }
}

static uint64_t MS wdf_queue_device1413(wdf1413_globals *globals,uint64_t handle){
 if(!wdf_object_scope1413(globals))return 0;
 wdf_object1413 *queue=wdf_live_queue1413(handle);
 return queue?queue->parent:0;
}

static uint64_t MS wdf_default_queue1413(wdf1413_globals *globals,uint64_t device){
 wdf_object1413 *queue=wdf_live_queue1413(wdf1413.default_queue);
 return wdf_object_scope1413(globals)&&device&&device==wdf1413.device_handle&&
        queue&&!queue->closing?queue->handle:0;
}

static unsigned wdf_control_live1413(wdf1413_globals *globals,uint64_t request){
 return wdf_control1413&&wdf_object_scope1413(globals)&&request&&request==wdf1413.file.request;
}

static uint64_t MS wdf_control_get_queue1413(wdf1413_globals *globals,uint64_t request){
 if(!wdf_control_live1413(globals,request)||wdf_control1413->completions)return 0;
 uint64_t handle=wdf_control1413->next?wdf_control1413->next:wdf_control1413->queue;
 return wdf_live_queue1413(handle)?handle:0;
}

static void MS wdf_object_reference1413(wdf1413_globals *globals,uint64_t handle,
                                        void *tag,int32_t line,const char *file){
 (void)tag;(void)line;(void)file;
 if(!wdf_object_scope1413(globals))return;
 wdf_object1413 *object=wdf_object_find1413(handle);
 unsigned *refs=wdf_control_live1413(globals,handle)?&wdf_control1413->driver_refs:
                 object&&!object->closing?&object->driver_refs:0;
 if(!refs||*refs==UINT32_MAX)fail8("Invalid private WDF object reference.");
 ++*refs;
}

static void MS wdf_object_dereference1413(wdf1413_globals *globals,uint64_t handle,
                                          void *tag,int32_t line,const char *file){
 (void)tag;(void)line;(void)file;
 if(!wdf_object_scope1413(globals))return;
 wdf_object1413 *object=wdf_object_find1413(handle);
 unsigned *refs=wdf_control_live1413(globals,handle)?&wdf_control1413->driver_refs:
                 object?&object->driver_refs:0;
 if(!refs||!*refs)fail8("Unbalanced private WDF object reference.");
 --*refs;
 if(object)wdf_object_finalize1413(object);
}

static int32_t MS wdf_mark_cancelable_ex1413(wdf1413_globals *globals,uint64_t request,uintptr_t routine){
 if(!wdf_control_live1413(globals,request)||wdf_control1413->completions||wdf_control1413->next||
    wdf_control1413->cancel_routine||!driver_callback1413(feature_module1413,routine))return wdf_invalid1413;
 if(wdf_control1413->cancelled)return (int32_t)0xc0000120u;
 wdf_control1413->cancel_routine=routine;
 return 0;
}

static void MS wdf_mark_cancelable1413(wdf1413_globals *globals,uint64_t request,uintptr_t routine){
 int32_t status=wdf_mark_cancelable_ex1413(globals,request,routine);
 if(status==(int32_t)0xc0000120u)((void(MS*)(uint64_t))routine)(request);
 else if(status<0)fail8("Invalid private WDF cancellation registration.");
}

static int32_t MS wdf_unmark_cancelable1413(wdf1413_globals *globals,uint64_t request){
 if(!wdf_control_live1413(globals,request)||wdf_control1413->completions)return wdf_invalid1413;
 if(wdf_control1413->cancelled)return (int32_t)0xc0000120u;
 if(!wdf_control1413->cancel_routine)return wdf_invalid1413;
 wdf_control1413->cancel_routine=0;
 return 0;
}

static uint8_t MS wdf_is_cancelled1413(wdf1413_globals *globals,uint64_t request){
 return wdf_control_live1413(globals,request)&&wdf_control1413->cancelled;
}

static int32_t MS wdf_control_forward1413(wdf1413_globals *globals,uint64_t request,
                                         uint64_t target){
 if(!wdf_control_live1413(globals,request)||
    wdf_control1413->stopping||wdf_control1413->cancel_routine||target==wdf_control1413->queue||wdf_control1413->next||wdf_control1413->completions)
  return wdf_invalid1413;
 const wdf_object1413 *queue=wdf_live_queue1413(target);
 if(!queue)return wdf_invalid1413;
 if(queue->queue.purged)return (int32_t)0xc0200204u;
 wdf_control1413->next=target;
 return 0;
}

static void MS wdf_complete_info1413(wdf1413_globals *globals,uint64_t request,
                                    int32_t status,uint64_t information){
 if(!wdf_control_live1413(globals,request)){
  wdf_complete_open_info1413(globals,request,status,information);
  return;
 }
 wdf1413_control *control=wdf_control1413;
 if(control->next)control->completions=2;
 else if(control->completions<2)control->completions++;
 control->status=status;
 control->information=information;
}

static void MS wdf_control_set_information1413(wdf1413_globals *globals,uint64_t request,
                                               uint64_t information){
 if(wdf_control_live1413(globals,request)&&!wdf_control1413->completions&&!wdf_control1413->next)
  wdf_control1413->information=information;
}

static uint64_t MS wdf_control_get_information1413(wdf1413_globals *globals,uint64_t request){
 return wdf_control_live1413(globals,request)&&!wdf_control1413->completions&&!wdf_control1413->next?
        wdf_control1413->information:0;
}

static void MS wdf_complete1413(wdf1413_globals *globals,uint64_t request,int32_t status){
 wdf_complete_info1413(globals,request,status,wdf_control_get_information1413(globals,request));
}

static int32_t wdf_control_buffer1413(wdf1413_globals *globals,uint64_t request,
 size_t minimum,void **result,size_t *actual,unsigned output){
 if(!wdf_control_live1413(globals,request)||wdf_control1413->completions||wdf_control1413->next||
    !interface_access1413(result,sizeof(*result),2)||
    (actual&&!interface_access1413(actual,sizeof(*actual),2)))return wdf_invalid1413;
 *result=0;
 if(actual)*actual=0;
 size_t length=output?wdf_control1413->output:wdf_control1413->input;
 if(!length||minimum>length)return (int32_t)0xc0000023u;
 *result=output?wdf_control1413->output_buffer:wdf_control1413->input_buffer;
 if(actual)*actual=length;
 return 0;
}

static int32_t MS wdf_control_input1413(wdf1413_globals *globals,uint64_t request,
 size_t minimum,void **result,size_t *actual){
 return wdf_control_buffer1413(globals,request,minimum,result,actual,0);
}

static int32_t MS wdf_control_output1413(wdf1413_globals *globals,uint64_t request,
 size_t minimum,void **result,size_t *actual){
 return wdf_control_buffer1413(globals,request,minimum,result,actual,1);
}

/* The request owns the buffer. Its WDFMEMORY view expires with it. */
static int32_t wdf_control_memory1413(wdf1413_globals *globals,uint64_t request,
                                      uint64_t *result,unsigned output){
 if(!wdf_control_live1413(globals,request)||wdf_control1413->completions||wdf_control1413->next||
    !interface_access1413(result,sizeof(*result),2))return wdf_invalid1413;
 *result=0;
 wdf1413_control *control=wdf_control1413;
 size_t length=output?control->output:control->input;
 if(!length)return (int32_t)0xc0000023u;
 uint64_t *handle=output?&control->output_memory:&control->input_memory;
 if(!*handle){
  int32_t status=wdf_object_make1413(globals,0,handle,WDF_OBJECT_MEMORY1413);
  if(status<0)return status;
  wdf_object1413 *memory=wdf_object_find1413(*handle);
  memory->memory.buffer=output?control->output_buffer:control->input_buffer;
  memory->memory.length=length;
 }
 *result=*handle;
 return 0;
}

static int32_t MS wdf_control_input_memory1413(wdf1413_globals *globals,uint64_t request,uint64_t *result){
 return wdf_control_memory1413(globals,request,result,0);
}

static int32_t MS wdf_control_output_memory1413(wdf1413_globals *globals,uint64_t request,uint64_t *result){
 return wdf_control_memory1413(globals,request,result,1);
}

enum { WDF_STOP_SUSPEND1413=1,WDF_STOP_PURGE1413=2 };

static void MS wdf_stop_ack1413(wdf1413_globals *globals,uint64_t request,uint8_t requeue){
 if(!wdf_control_live1413(globals,request)||wdf_control1413->completions||
    wdf_control1413->stopping!=WDF_STOP_SUSPEND1413||wdf_control1413->acknowledged)return;
 wdf_control1413->acknowledged=requeue?2:1;
}

static void wdf_control_stop1413(wdf1413_control *control,wdf_object1413 *target){
 if(!target||!target->queue.stop)return;
 uint64_t queue=target->handle,request=wdf1413.file.request;
 uint64_t session=driver_usb_session1413;
 uint32_t state=0;
 if(session&&target->queue.power_managed&&target->queue.resume&&
    !sys8(W8_SYS_USB_INTERFACE1413,W8_USB_INTERFACE_LINK_STATE1413,session,(uintptr_t)&state,sizeof(state),0)&&
    state==W8_USB_LINK_SUSPENDED1413){
  control->stopping=WDF_STOP_SUSPEND1413;
  control->acknowledged=0;
  ((void(MS*)(uint64_t,uint64_t,uint32_t))target->queue.stop)(queue,request,control->stopping);
  if(control->completions)return;
  target=wdf_live_queue1413(queue);
  if(target&&control->acknowledged&&
     !sys8(W8_SYS_USB_INTERFACE1413,W8_USB_INTERFACE_RESUME1413,session,0,0,0)){
   control->stopping=0;
   if(control->acknowledged==2)control->next=queue;
   else ((void(MS*)(uint64_t,uint64_t))target->queue.resume)(queue,request);
   wdf_work_drain1413(0);
   if(control->completions||control->next)return;
   target=wdf_live_queue1413(queue);
  }
 }
 if(!target)return;
 control->stopping=WDF_STOP_PURGE1413;
 ((void(MS*)(uint64_t,uint64_t,uint32_t))target->queue.stop)(queue,request,control->stopping);
 wdf_work_drain1413(0);
}

static int32_t wdf_dispatch_control1413(uint32_t code,void *buffer,void *transfer,uint32_t input,
                                        uint32_t output,uint32_t *written){
 uint64_t queue=wdf_default_queue1413(&wdf1413.globals,wdf1413.device_handle);
 if(!queue)return wdf_unsupported1413;
 if(wdf_serial1413==UINT64_MAX)return (int32_t)0xc000009au;
 int32_t status=wdf_context_open1413(&wdf1413.request_context,&wdf1413.request_spec);
 if(status<0)return status;
 wdf1413_control control={.input_buffer=buffer,.output_buffer=transfer,.input=input,.output=output};
 wdf1413.file.request=++wdf_serial1413;
 wdf_control1413=&control;
 for(unsigned hop=0;queue&&hop<WDF_OBJECT_SLOTS1413;hop++){
  wdf_object1413 *target=wdf_live_queue1413(queue);
  control.queue=queue;
  control.next=0;
  if(target&&target->queue.stopped&&!target->queue.purged){
   control.status=(int32_t)0x80000011u; /* The private runtime cannot hold this request across calls. */
   control.completions=1;
   break;
  }
  if(target&&target->queue.purged){
   control.status=(int32_t)0xc0000184u;
   control.completions=1;
   break;
  }
  if(!target||(!target->queue.control&&!target->queue.otherwise)){
   control.status=wdf_unsupported1413;
   control.completions=1;
   break;
  }
  if(target->queue.control)
   ((void(MS*)(uint64_t,uint64_t,size_t,size_t,uint32_t))target->queue.control)
    (queue,wdf1413.file.request,output,input,code);
  else
   ((void(MS*)(uint64_t,uint64_t))target->queue.otherwise)(queue,wdf1413.file.request);
  wdf_usb_drain_transfer1413();
  wdf_work_drain1413(0);
  if(control.completions)break;
  if(!control.next)wdf_control_stop1413(&control,wdf_live_queue1413(queue));
  if(!control.next&&!control.completions&&control.cancel_routine){
   uintptr_t routine=control.cancel_routine;
   control.cancel_routine=0;
   control.cancelled=1;
   ((void(MS*)(uint64_t))routine)(wdf1413.file.request);
   wdf_usb_drain_transfer1413();
  }
  if(control.completions||control.next)wdf_queue_notify_stopped1413(queue);
  if(control.completions)break;
  queue=control.next;
 }
 if(control.driver_refs)fail8("Private WDF control retained after dispatch.");
 wdf_control1413=0;
 wdf_queue_notify_stopped1413(control.queue);
 if(control.input_memory)wdf_object_retire1413(wdf_object_find1413(control.input_memory));
 if(control.output_memory)wdf_object_retire1413(wdf_object_find1413(control.output_memory));
 wdf_context_close1413(wdf1413.file.request,&wdf1413.request_context);
 wdf1413.file.request=0;
 if(control.completions!=1||control.status==0x103||control.information>output)
  return (int32_t)0xc000003eu;
 if(control.status>=0)*written=(uint32_t)control.information;
 return control.status;
}
