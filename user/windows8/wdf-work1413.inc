/* Private work items run on a passive worker at serialized dispatch
 * boundaries, before request or device context can be destroyed. */
typedef struct {
 uint32_t size;
 uintptr_t callback;
 uint8_t automatic;
} wdf1413_work_config;
_Static_assert(sizeof(wdf1413_work_config)==24,"KMDF work item layout");
static unsigned wdf_work_draining1413;

static wdf_object1413 *wdf_work_find1413(uint64_t handle){
 wdf_object1413 *object=wdf_object_find1413(handle);
 return object&&!object->closing&&object->kind==WDF_OBJECT_WORK1413?object:0;
}

static int32_t MS wdf_work_create1413(wdf1413_globals *globals,const wdf1413_work_config *config,
 const wdf1413_object_attributes *attributes,uint64_t *result){
 if(!wdf_object_scope1413(globals)||!interface_access1413(result,sizeof(*result),2))
  return wdf_invalid1413;
 *result=0;
 if(!interface_access1413(config,sizeof(*config),1)||config->size!=sizeof(*config)||
    config->automatic>1||!driver_callback1413(feature_module1413,config->callback)||
    !interface_access1413(attributes,sizeof(*attributes),1))return wdf_invalid1413;
 uint64_t parent=attributes->parent;
 while(parent&&parent!=wdf1413.device_handle){
  const wdf_object1413 *object=wdf_object_find1413(parent);
  if(!object||object->closing)return wdf_invalid1413;
  parent=object->parent;
 }
 if(!parent)return wdf_invalid1413;
 uint64_t handle=0;
 int32_t status=wdf_object_make1413(globals,attributes,&handle,WDF_OBJECT_WORK1413);
 if(status<0)return status;
 wdf_object_find1413(handle)->work.callback=config->callback;
 *result=handle;
 return 0;
}

static void MS wdf_work_enqueue1413(wdf1413_globals *globals,uint64_t handle){
 if(!wdf_object_scope1413(globals)||wdf1413.objects_closing)return;
 wdf_object1413 *item=wdf_work_find1413(handle);
 if(!item||item->work.scheduled)return;
 if(wdf_serial1413==UINT64_MAX)fail8("Private WDF work schedule exhausted.");
 item->work.scheduled=++wdf_serial1413;
}

static uint64_t MS wdf_work_parent1413(wdf1413_globals *globals,uint64_t handle){
 const wdf_object1413 *item=wdf_work_find1413(handle);
 return wdf_object_scope1413(globals)&&item?item->parent:0;
}

static unsigned MS wdf_work_run1413(void *context){
 uint64_t requested=*(const uint64_t *)context;
 uint64_t original=__atomic_exchange_n(&wdf1413.thread,tid142(),__ATOMIC_ACQ_REL);
 for(unsigned pass=0;;++pass){
  wdf_object1413 *next=0;
  if(requested){
   next=wdf_work_find1413(requested);
   if(next&&!next->work.scheduled)next=0;
  }else{
   for(unsigned i=0;i<WDF_OBJECT_SLOTS1413;i++){
    wdf_object1413 *item=wdf_objects1413[i];
    if(item&&!item->closing&&item->kind==WDF_OBJECT_WORK1413&&item->work.scheduled&&
       (!next||item->work.scheduled<next->work.scheduled))next=item;
   }
  }
  if(!next)break;
  if(pass==128)fail8("Private WDF work did not finish at teardown.");
  next->work.scheduled=0;
  ((void(MS*)(uint64_t))next->work.callback)(next->handle);
 }
 __atomic_store_n(&wdf1413.thread,original,__ATOMIC_RELEASE);
 return 0;
}

static void wdf_work_drain1413(uint64_t requested){
 for(unsigned i=0;i<WDF_OBJECT_SLOTS1413;i++){
  const wdf_object1413 *item=wdf_objects1413[i];
  if(!item||item->closing||item->kind!=WDF_OBJECT_WORK1413||!item->work.scheduled||
     (requested&&item->handle!=requested))continue;
  if(wdf_work_draining1413)fail8("Private WDF work cannot flush from its worker.");
  wdf_work_draining1413=1;
  HANDLE worker=driver_worker_start1413(wdf_work_run1413,&requested);
  if(!worker)fail8("Private WDF worker could not start.");
  driver_worker_join1413(worker);
  wdf_work_draining1413=0;
  return;
 }
}

static void MS wdf_work_flush1413(wdf1413_globals *globals,uint64_t handle){
 if(wdf_object_scope1413(globals)&&wdf_work_find1413(handle))wdf_work_drain1413(handle);
}
