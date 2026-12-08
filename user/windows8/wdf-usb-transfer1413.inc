/* Synchronous private bulk transfers use the configured xHCI endpoints. */
typedef struct {
 uint32_t type;
 void *value;
 union { uint32_t size; const size_t *offset; } access;
} wdf1413_memory_descriptor;
typedef struct {uint32_t size,flags;int64_t timeout;} wdf1413_send_options;
_Static_assert(sizeof(wdf1413_memory_descriptor)==24&&sizeof(wdf1413_send_options)==16,
               "KMDF transfer layouts");

static wdf_object1413 *wdf_io_target1413(wdf1413_globals *globals,uint64_t handle){
 wdf_object1413 *object=wdf_usb_object1413(globals,handle,WDF_OBJECT_USB_PIPE1413);
 if(!object)object=wdf_usb_object1413(globals,handle,WDF_OBJECT_USB_TARGET1413);
 return object?object:wdf_usb_object1413(globals,handle,WDF_OBJECT_LOCAL_TARGET1413);
}

static unsigned wdf_usb_session_live1413(void){
 return driver_usb_session1413&&sys8(W8_SYS_USB_INTERFACE1413,W8_USB_INTERFACE_CURRENT1413,
                                     0,0,0,0)==driver_usb_session1413;
}

static uint64_t MS wdf_device_io_target1413(wdf1413_globals *globals,uint64_t device){
 if(!wdf_object_scope1413(globals)||!wdf_physical_device1413(globals,device)||
    !wdf_usb_session_live1413())return 0;
 wdf_object1413 *target=wdf_usb_object1413(globals,wdf1413.local_target,WDF_OBJECT_LOCAL_TARGET1413);
 if(target)return target->handle;
 const wdf1413_object_attributes owned={.size=sizeof(owned),.execution=1,.synchronization=1,.parent=device};
 uint64_t handle=0;
 if(wdf_object_make1413(globals,&owned,&handle,WDF_OBJECT_LOCAL_TARGET1413)<0)return 0;
 wdf1413.local_target=handle;
 return handle;
}

static uint64_t MS wdf_io_target_device1413(wdf1413_globals *globals,uint64_t handle){
 return wdf_io_target1413(globals,handle)?wdf1413.device_handle:0;
}

static wdm1413_device_object *MS wdf_io_target_wdm1413(wdf1413_globals *globals,uint64_t handle){
 return wdf_io_target1413(globals,handle)&&wdf_usb_session_live1413()?driver_usb_pdo1413:0;
}

enum { WDF_TARGET_STARTED1413=1,WDF_TARGET_STOPPED1413=2,WDF_TARGET_DELETED1413=5,WDF_TARGET_PURGED1413=6 };

static int32_t MS wdf_usb_target_start1413(wdf1413_globals *globals,uint64_t handle){
 wdf_object1413 *target=wdf_io_target1413(globals,handle);
 if(!target)return (int32_t)0xc0000008u;
 if(!wdf_usb_session_live1413())return (int32_t)0xc000009du;
 target->usb.io_state=WDF_TARGET_STARTED1413;
 return 0;
}

static void MS wdf_usb_target_stop1413(wdf1413_globals *globals,uint64_t handle,unsigned action){
 wdf_object1413 *target=wdf_io_target1413(globals,handle);
 if(target&&action>=1&&action<=3)target->usb.io_state=WDF_TARGET_STOPPED1413;
}

static unsigned MS wdf_usb_target_state1413(wdf1413_globals *globals,uint64_t handle){
 const wdf_object1413 *target=wdf_io_target1413(globals,handle);
 if(!target)return 0;
 if(!wdf_usb_session_live1413())return WDF_TARGET_DELETED1413;
 return target->usb.io_state?target->usb.io_state:WDF_TARGET_STARTED1413;
}

static void MS wdf_io_target_purge1413(wdf1413_globals *globals,uint64_t handle,unsigned action){
 wdf_object1413 *target=wdf_io_target1413(globals,handle);
 /* The owning dispatcher serializes sends and completes them before
  * returning. No transfer can be in flight when it purges this target. */
 if(target&&(action==1||action==2))target->usb.io_state=WDF_TARGET_PURGED1413;
}

static void MS wdf_usb_allow_short_buffer1413(wdf1413_globals *globals,uint64_t handle){
 wdf_object1413 *pipe=wdf_usb_object1413(globals,handle,WDF_OBJECT_USB_PIPE1413);
 if(pipe)pipe->usb.allow_short_buffer=1;
}

static int32_t wdf_usb_pipe_transfer1413(wdf1413_globals *globals,uint64_t handle,uint64_t request,
 const wdf1413_send_options *options,const wdf1413_memory_descriptor *memory,uint32_t *done,unsigned input){
 if(done&&!interface_access1413(done,sizeof(*done),2))return wdf_invalid1413;
 if(done)*done=0;
 const wdf_object1413 *pipe=wdf_usb_object1413(globals,handle,WDF_OBJECT_USB_PIPE1413);
 if(!pipe)return (int32_t)0xc0000008u;
 if(pipe->usb.io_state>WDF_TARGET_STARTED1413)return (int32_t)0xc0000184u;
 if(options){
  if(!interface_access1413(options,sizeof(*options),1)||options->size!=sizeof(*options))
   return wdf_invalid1413;
  if(options->flags&~1u)return wdf_unsupported1413;
 }
 if(request){
  const wdf_object1413 *object=wdf_object_find1413(request);
  if(!object||object->closing||object->kind!=WDF_OBJECT_REQUEST1413||
     (object->request->target&&object->request->target!=handle))return wdf_invalid1413;
 }
 if(!interface_access1413(memory,sizeof(*memory),1))return wdf_invalid1413;
 void *buffer;
 size_t size;
 if(memory->type==1){
  buffer=memory->value;
  size=memory->access.size;
 }else if(memory->type==3&&!memory->access.offset){
  buffer=wdf_memory_buffer1413(globals,(uintptr_t)memory->value,&size);
 }else return wdf_unsupported1413;
 unsigned endpoint=pipe->usb.descriptor[2];
 if(!buffer||!size||size>W8_USB_BULK_MAX1413||!!(endpoint&128)!=input||
    !interface_access1413(buffer,size,input?2:1))return wdf_invalid1413;
 unsigned packet=(pipe->usb.descriptor[4]|pipe->usb.descriptor[5]<<8)&0x7ff;
 if(input&&!pipe->usb.allow_short_buffer&&(!packet||size%packet))return wdf_invalid1413;
 w8_usb_bulk_request1413 transfer={.buffer=(uintptr_t)buffer,.length=(uint32_t)size,.endpoint=endpoint};
 unsigned cancellable=wdf_control1413&&wdf_control1413->cancel_routine;
 int64_t result=(int64_t)sys8(W8_SYS_USB_INTERFACE1413,
                              cancellable?W8_USB_INTERFACE_BULK_BEGIN1413:W8_USB_INTERFACE_BULK1413,
                              driver_usb_session1413,(uintptr_t)&transfer,sizeof(transfer),0);
 if(cancellable&&result==-997){
  uint64_t owner=tid142();
  __atomic_store_n(&driver_wdf_cancel_owner1413,owner,__ATOMIC_RELEASE);
  do{
   if(__atomic_load_n(&driver_wdf_cancel_owner1413,__ATOMIC_ACQUIRE)&WDF_CANCEL_SIGNALED1413){
    int64_t cancelled=(int64_t)sys8(W8_SYS_USB_INTERFACE1413,W8_USB_INTERFACE_BULK_CANCEL1413,
                                    driver_usb_session1413,0,0,0);
    if(cancelled!=-170){result=cancelled;break;}
   }
   result=(int64_t)sys8(W8_SYS_USB_INTERFACE1413,W8_USB_INTERFACE_BULK_POLL1413,
                          driver_usb_session1413,(uintptr_t)&transfer,sizeof(transfer),0);
   if(result==-997)sys8(W8_SYS_SLEEP,1,0,0,0,0);
  }while(result==-997);
  __atomic_store_n(&driver_wdf_cancel_owner1413,0,__ATOMIC_RELEASE);
 }
 if(result==-995)return (int32_t)0xc0000120u;
 if(result==-6)return (int32_t)0xc000009du;
 if(result==-121)return (int32_t)0xc00000b5u;
 if(result==-50)return wdf_unsupported1413;
 if(result<0||(uint64_t)result>size)return (int32_t)0xc0000185u;
 if(done)*done=(uint32_t)result;
 return 0;
}

static int32_t MS wdf_usb_pipe_write1413(wdf1413_globals *globals,uint64_t handle,uint64_t request,
 const wdf1413_send_options *options,const wdf1413_memory_descriptor *memory,uint32_t *done){
 return wdf_usb_pipe_transfer1413(globals,handle,request,options,memory,done,0);
}

static int32_t MS wdf_usb_pipe_read1413(wdf1413_globals *globals,uint64_t handle,uint64_t request,
 const wdf1413_send_options *options,const wdf1413_memory_descriptor *memory,uint32_t *done){
 return wdf_usb_pipe_transfer1413(globals,handle,request,options,memory,done,1);
}

static wdf1413_transfer *wdf_usb_request_transfer1413(wdf1413_globals *globals,uint64_t request){
 if(!wdf_object_scope1413(globals))return 0;
 if(wdf_control_live1413(globals,request))
  return wdf_control1413->completions||wdf_control1413->next?0:&wdf_control1413->transfer;
 const wdf_object1413 *object=wdf_object_find1413(request);
 return object&&!object->closing&&object->kind==WDF_OBJECT_REQUEST1413?&object->request->transfer:0;
}

/* Formatting binds a live request to a pipe and memory range; sending is separate. */
static int32_t wdf_usb_format_pipe1413(wdf1413_globals *globals,uint64_t pipe_handle,
 uint64_t request,uint64_t memory_handle,const size_t *range,unsigned input){
 wdf1413_transfer *transfer=wdf_usb_request_transfer1413(globals,request);
 if(!transfer||transfer->pending)return wdf_invalid1413;
 const wdf_object1413 *owned=wdf_object_find1413(request);
 if(owned&&owned->request->target&&owned->request->target!=pipe_handle)return wdf_invalid1413;
 const wdf_object1413 *pipe=wdf_usb_object1413(globals,pipe_handle,WDF_OBJECT_USB_PIPE1413);
 if(!pipe||!!(pipe->usb.descriptor[2]&128)!=input)return wdf_invalid1413;
 size_t offset=0,length=0,capacity=0;
 if(memory_handle&&!wdf_memory_buffer1413(globals,memory_handle,&capacity))return wdf_invalid1413;
 if(range){
  if(!interface_access1413(range,2*sizeof(*range),1)||!memory_handle)return wdf_invalid1413;
  offset=range[0];
  length=range[1];
 }
 if(offset>capacity||length>capacity-offset)return wdf_invalid1413;
 if(!length)length=capacity-offset;
 transfer->pipe=pipe_handle;
 transfer->memory=memory_handle;
 transfer->offset=offset;
 transfer->length=length;
 return 0;
}

static int32_t MS wdf_usb_format_write1413(wdf1413_globals *globals,uint64_t pipe,
 uint64_t request,uint64_t memory,const size_t *range){
 return wdf_usb_format_pipe1413(globals,pipe,request,memory,range,0);
}

static int32_t MS wdf_usb_format_read1413(wdf1413_globals *globals,uint64_t pipe,
 uint64_t request,uint64_t memory,const size_t *range){
 return wdf_usb_format_pipe1413(globals,pipe,request,memory,range,1);
}

/* AMD64 WDF completion layout: the USB details are at Parameters.Usb. */
typedef struct {
 uint32_t usbd_status,type;
 uint64_t memory;
 size_t length,offset;
} wdf1413_usb_completion;
typedef struct {
 uint32_t size,type;
 int32_t status;
 uint64_t information;
 const wdf1413_usb_completion *usb;
 uint64_t reserved[3];
} wdf1413_request_completion;
_Static_assert(sizeof(wdf1413_request_completion)==56&&
               offsetof(wdf1413_request_completion,usb)==24&&
               offsetof(wdf1413_usb_completion,length)==16,"KMDF USB completion layouts");

static void MS wdf_usb_set_completion1413(wdf1413_globals *globals,uint64_t request,
                                          uintptr_t routine,uintptr_t context){
 wdf1413_transfer *transfer=wdf_usb_request_transfer1413(globals,request);
 if(!transfer||transfer->pending)return;
 if(routine&&!driver_callback1413(feature_module1413,routine))
  fail8("Invalid private WDF completion routine.");
 transfer->callback=routine;
 transfer->context=context;
}

static int32_t MS wdf_usb_request_status1413(wdf1413_globals *globals,uint64_t request){
 const wdf1413_transfer *transfer=wdf_usb_request_transfer1413(globals,request);
 return transfer?transfer->status:wdf_invalid1413;
}

static void wdf_usb_execute_transfer1413(uint64_t request,wdf1413_transfer *transfer,const wdf_object1413 *pipe,
                                          unsigned notify){
 wdf1413_globals *globals=&wdf1413.globals;
 unsigned input=!!(pipe->usb.descriptor[2]&128);
 size_t capacity=0,offset=transfer->offset,length=transfer->length;
 uint8_t *buffer=wdf_memory_buffer1413(globals,transfer->memory,&capacity);
 uint32_t done=0;
 int32_t status=wdf_invalid1413;
 if(transfer->cancelled)status=(int32_t)0xc0000120u;
 else if(buffer&&offset<=capacity&&length<=capacity-offset&&length<=W8_USB_BULK_MAX1413){
  wdf1413_memory_descriptor memory={.type=1,.value=buffer+offset,.access.size=(uint32_t)length};
  status=wdf_usb_pipe_transfer1413(globals,pipe->handle,0,0,&memory,&done,input);
 }
 if(notify&&status==(int32_t)0xc0000120u&&wdf_control1413->cancel_routine){
  uintptr_t routine=wdf_control1413->cancel_routine;
  wdf_control1413->cancel_routine=0;
  wdf_control1413->cancelled=1;
  ((void(MS*)(uint64_t))routine)(wdf1413.file.request);
 }
 transfer->pending=0;
 transfer->status=status;
 if(notify){
  uint32_t usbd_status=0;
  switch((uint32_t)status){
  case 0xc0000120u:usbd_status=0xc0010000u;break; /* USBD_STATUS_CANCELED */
  case 0xc00000b5u:usbd_status=0xc0006000u;break; /* USBD_STATUS_TIMEOUT */
  case 0xc000009du:usbd_status=0xc0007000u;break; /* USBD_STATUS_DEVICE_GONE */
  default:if(status<0)usbd_status=0x80000000u;break;
  }
  wdf1413_usb_completion usb={.usbd_status=usbd_status,.type=input?6:5,
   .memory=transfer->memory,.length=done,.offset=offset};
  wdf1413_request_completion completion={.size=sizeof(completion),.type=0x40,.status=status,
   .information=done,.usb=&usb};
  ((void(MS*)(uint64_t,uint64_t,const wdf1413_request_completion *,uintptr_t))transfer->callback)
   (request,pipe->handle,&completion,transfer->context);
 }
}

static uint8_t MS wdf_usb_send_request1413(wdf1413_globals *globals,uint64_t request,uint64_t target,
                                          const wdf1413_send_options *options){
 wdf1413_transfer *transfer=wdf_usb_request_transfer1413(globals,request);
 if(!transfer||transfer->pending)return 0;
 transfer->status=wdf_invalid1413;
 const wdf_object1413 *pipe=wdf_usb_object1413(globals,target,WDF_OBJECT_USB_PIPE1413);
 if(!pipe||target!=transfer->pipe||!transfer->length)return 0;
 if(!wdf_usb_session_live1413()){transfer->status=(int32_t)0xc000009du;return 0;}
 if(pipe->usb.io_state>WDF_TARGET_STARTED1413){transfer->status=(int32_t)0xc0000184u;return 0;}
 unsigned flags=0;
 if(options){
  if(!interface_access1413(options,sizeof(*options),1)||options->size!=sizeof(*options))return 0;
  flags=options->flags;
  if(flags&~2u){transfer->status=wdf_unsupported1413;return 0;}
 }
 if(flags&2u){
  if(transfer->callback)return 0;
  wdf_usb_execute_transfer1413(request,transfer,pipe,0);
  return 1;
 }
 if(!transfer->callback||!wdf_control1413||wdf_control1413->completions||
    wdf_control1413->pending_transfer)return 0;
 wdf_control1413->pending_transfer=request;
 transfer->status=0x103;
 transfer->cancelled=0;
 transfer->pending=1;
 return 1;
}

static uint8_t MS wdf_usb_cancel_sent1413(wdf1413_globals *globals,uint64_t request){
 wdf1413_transfer *transfer=wdf_usb_request_transfer1413(globals,request);
 if(!transfer||!transfer->pending||transfer->cancelled)return 0;
 transfer->cancelled=1;
 return 1;
}

static void wdf_usb_drain_transfer1413(void){
 wdf1413_control *control=wdf_control1413;
 for(unsigned i=0;i<64&&control->pending_transfer&&!control->completions;i++){
  uint64_t request=control->pending_transfer;
  wdf1413_transfer *transfer=wdf_usb_request_transfer1413(&wdf1413.globals,request);
  if(!transfer)fail8("Private WDF request retired with a queued transfer.");
  const wdf_object1413 *pipe=wdf_usb_object1413(&wdf1413.globals,transfer->pipe,WDF_OBJECT_USB_PIPE1413);
  if(!pipe)fail8("Private WDF pipe retired with a queued transfer.");
  if(control->cancel_routine){
   uint64_t owner=tid142();
   __atomic_store_n(&driver_wdf_cancel_owner1413,owner,__ATOMIC_RELEASE);
   // Let another ready app thread cancel before handing the transfer to xHCI.
   sys8(W8_SYS_SLEEP,0,0,0,0,0);
   uint64_t state=__atomic_exchange_n(&driver_wdf_cancel_owner1413,0,__ATOMIC_ACQ_REL);
   if(state&WDF_CANCEL_SIGNALED1413){
    uintptr_t routine=control->cancel_routine;
    control->cancel_routine=0;
    control->cancelled=1;
    ((void(MS*)(uint64_t))routine)(wdf1413.file.request);
    transfer->cancelled=1;
   }
  }
  control->pending_transfer=0;
  wdf_usb_execute_transfer1413(request,transfer,pipe,1);
 }
 if(control->pending_transfer)fail8("Private WDF transfer did not drain before request retirement.");
}
