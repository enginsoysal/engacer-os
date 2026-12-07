/* Private buffered device controls are delivered on the owning thread. */
typedef struct {
 uint32_t size,dispatch,power;
 uint8_t allow_zero,is_default;
 uintptr_t otherwise,read,write,control,internal,stop,resume,canceled;
 uint32_t presented;
 uintptr_t driver;
} wdf1413_queue_config;
_Static_assert(sizeof(wdf1413_queue_config)==96,"KMDF queue configuration layout");

typedef struct {
 void *buffer;
 uint32_t input,output;
 uint64_t information;
 unsigned completions;
 int32_t status;
} wdf1413_control;

static wdf1413_control *wdf_control1413;

static int32_t MS wdf_queue_create1413(wdf1413_globals *globals,uint64_t device,
 const wdf1413_queue_config *config,const wdf1413_object_attributes *attributes,uint64_t *result){
 if(!wdf_object_scope1413(globals)||!device||device!=wdf1413.device_handle||
    !interface_access1413(config,sizeof(*config),1)||config->size!=sizeof(*config)||
    (result&&!interface_access1413(result,sizeof(*result),2)))return wdf_invalid1413;
 if(result)*result=0;
 wdf1413_queue_config local=*config;
 if(local.driver||local.power>2||local.allow_zero>1||local.is_default>1)return wdf_invalid1413;
 if(!local.is_default||local.dispatch<1||local.dispatch>2||local.internal||
    local.stop||local.resume||local.canceled||
    (local.dispatch==1&&local.presented))return wdf_unsupported1413;
 if(wdf_object_find1413(wdf1413.default_queue))return (int32_t)0xc0000035u;
 uintptr_t callbacks[]={local.otherwise,local.read,local.write,local.control};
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
 wdf1413.default_queue=queue;
 wdf1413.queue_control=local.control;
 wdf1413.queue_otherwise=local.otherwise;
 if(result)*result=queue;
 return 0;
}

static uint64_t MS wdf_default_queue1413(wdf1413_globals *globals,uint64_t device){
 wdf_object1413 *queue=wdf_object_find1413(wdf1413.default_queue);
 return wdf_object_scope1413(globals)&&device&&device==wdf1413.device_handle&&
        queue&&!queue->closing?queue->handle:0;
}

static unsigned wdf_control_live1413(wdf1413_globals *globals,uint64_t request){
 return wdf_control1413&&wdf_object_scope1413(globals)&&request&&request==wdf1413.file.request;
}

static void MS wdf_complete_info1413(wdf1413_globals *globals,uint64_t request,
                                    int32_t status,uint64_t information){
 if(!wdf_control_live1413(globals,request)){
  wdf_complete_open_info1413(globals,request,status,information);
  return;
 }
 wdf1413_control *control=wdf_control1413;
 if(control->completions<2)control->completions++;
 control->status=status;
 control->information=information;
}

static void MS wdf_complete1413(wdf1413_globals *globals,uint64_t request,int32_t status){
 wdf_complete_info1413(globals,request,status,0);
}

static int32_t wdf_control_buffer1413(wdf1413_globals *globals,uint64_t request,
 size_t minimum,void **result,size_t *actual,unsigned output){
 if(!wdf_control_live1413(globals,request)||wdf_control1413->completions||
    !interface_access1413(result,sizeof(*result),2)||
    (actual&&!interface_access1413(actual,sizeof(*actual),2)))return wdf_invalid1413;
 *result=0;
 if(actual)*actual=0;
 size_t length=output?wdf_control1413->output:wdf_control1413->input;
 if(!length||minimum>length)return (int32_t)0xc0000023u;
 *result=wdf_control1413->buffer;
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

static int32_t wdf_dispatch_control1413(uint32_t code,void *buffer,uint32_t input,
                                        uint32_t output,uint32_t *written){
 uint64_t queue=wdf_default_queue1413(&wdf1413.globals,wdf1413.device_handle);
 if(!queue||(!wdf1413.queue_control&&!wdf1413.queue_otherwise))return wdf_unsupported1413;
 if(wdf_serial1413==UINT64_MAX)return (int32_t)0xc000009au;
 int32_t status=wdf_context_open1413(&wdf1413.request_context,&wdf1413.request_spec);
 if(status<0)return status;
 wdf1413_control control={.buffer=buffer,.input=input,.output=output};
 wdf1413.file.request=++wdf_serial1413;
 wdf_control1413=&control;
 if(wdf1413.queue_control)
  ((void(MS*)(uint64_t,uint64_t,size_t,size_t,uint32_t))wdf1413.queue_control)
   (queue,wdf1413.file.request,output,input,code);
 else
  ((void(MS*)(uint64_t,uint64_t))wdf1413.queue_otherwise)(queue,wdf1413.file.request);
 wdf_control1413=0;
 wdf_context_close1413(wdf1413.file.request,&wdf1413.request_context);
 wdf1413.file.request=0;
 if(control.completions!=1||control.status==0x103||control.information>output)
  return (int32_t)0xc000003eu;
 if(control.status>=0)*written=(uint32_t)control.information;
 return control.status;
}
