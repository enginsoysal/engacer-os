/* Private WDF object hierarchy. Collection entries hold references; handles
 * are never reused during a process lifetime even when a slot is reclaimed. */
enum { WDF_OBJECT_SLOTS1413=32,WDF_COLLECTION_SLOTS1413=32,
       WDF_OBJECT_PLAIN1413=1,WDF_OBJECT_COLLECTION1413=2,WDF_OBJECT_STRING1413=3,WDF_OBJECT_QUEUE1413=4,WDF_OBJECT_USB_TARGET1413=5,
       WDF_OBJECT_USB_INTERFACE1413=6,WDF_OBJECT_USB_PIPE1413=7,WDF_OBJECT_MEMORY1413=8,WDF_OBJECT_REQUEST1413=9,WDF_OBJECT_WORK1413=10,WDF_OBJECT_LOCAL_TARGET1413=11 };
typedef struct {
 uint64_t pipe,memory;
 size_t offset,length;
 uintptr_t callback,context;
 int32_t status;
 unsigned pending,cancelled;
} wdf1413_transfer;
typedef struct {
 uint64_t target;
 wdf1413_transfer transfer;
 wdm1413_irp irp;
 wdm1413_io_stack stacks[2];
} wdf1413_owned_request;
typedef struct {
 uint64_t handle,parent;
 unsigned kind,refs,driver_refs,closing,dead,count,slot;
 wdf1413_context context;
 wdm1413_unicode_string string;
 union {
  uint64_t items[WDF_COLLECTION_SLOTS1413];
  struct {uintptr_t callback;uint64_t scheduled;} work;
  wdf1413_owned_request *request;
  struct {
   void *buffer;
   size_t length;
   uint32_t tag;
  } memory;
  struct {
   uint64_t children[2];
   uint8_t descriptor[9];
   uint8_t io_state,allow_short_buffer;
  } usb;
  struct {
   uintptr_t otherwise,read,write,control,internal,stop,resume;
   unsigned power_managed,purged,stopped;
   uintptr_t stop_complete,stop_context;
  } queue;
 };
} wdf_object1413;
static wdf_object1413 *wdf_objects1413[WDF_OBJECT_SLOTS1413];

static wdf_object1413 *wdf_object_find1413(uint64_t handle){
 if(!handle)return 0;
 for(unsigned i=0;i<WDF_OBJECT_SLOTS1413;i++)
  if(wdf_objects1413[i]&&wdf_objects1413[i]->handle==handle)return wdf_objects1413[i];
 return 0;
}

static unsigned wdf_object_scope1413(const wdf1413_globals *globals){
 return wdf_globals_live1413(globals)&&!driver_execution_level1413()&&__atomic_load_n(&wdf1413.thread,__ATOMIC_ACQUIRE)==tid142();
}

static int32_t wdf_object_make1413(wdf1413_globals *globals,
 const wdf1413_object_attributes *attributes,uint64_t *result,unsigned kind){
 if(!wdf_object_scope1413(globals)||!wdf1413.driver_handle||wdf1413.objects_closing||
    !interface_access1413(result,sizeof(*result),2))return wdf_invalid1413;
 *result=0;
 uint64_t parent=wdf1413.driver_handle;
 wdf1413_object_attributes local;
 if(attributes){
  if(!interface_access1413(attributes,sizeof(*attributes),1))return wdf_invalid1413;
  local=*attributes;
  if(local.parent)parent=local.parent;
  local.parent=0;
  attributes=&local;
 }
 const wdf_object1413 *ancestor=wdf_object_find1413(parent);
 if(parent!=wdf1413.driver_handle&&parent!=wdf1413.device_handle&&
    (!ancestor||ancestor->closing))return wdf_invalid1413;
 wdf1413_context_spec spec;
 int32_t status=wdf_parse_attributes1413(attributes,&spec);
 if(status<0)return status;
 for(unsigned i=0;i<WDF_OBJECT_SLOTS1413;i++){
  if(wdf_objects1413[i])continue;
  if(wdf_serial1413==UINT64_MAX)break;
  wdf_object1413 *object=calloc8(1,sizeof(*object));
  if(!object)return (int32_t)0xc000009au;
  status=wdf_context_open1413(&object->context,&spec);
  if(status<0){free8(object);return status;}
  object->slot=i;
  wdf_objects1413[i]=object;
  object->handle=++wdf_serial1413;
  object->parent=parent;
  object->kind=kind;
  *result=object->handle;
  return 0;
 }
 return (int32_t)0xc000009au;
}

static int32_t MS wdf_object_create1413(wdf1413_globals *globals,
 const wdf1413_object_attributes *attributes,uint64_t *result){
 return wdf_object_make1413(globals,attributes,result,WDF_OBJECT_PLAIN1413);
}

static int32_t MS wdf_collection_create1413(wdf1413_globals *globals,
 const wdf1413_object_attributes *attributes,uint64_t *result){
 return wdf_object_make1413(globals,attributes,result,WDF_OBJECT_COLLECTION1413);
}

static const wdf1413_context *wdf_object_context1413(wdf1413_globals *globals,uint64_t handle){
 const wdf_object1413 *object=wdf_object_find1413(handle);
 return wdf_object_scope1413(globals)&&object?&object->context:0;
}

static void wdf_object_finalize1413(wdf_object1413 *object){
 if(!object->dead||object->refs||object->driver_refs)return;
 /* Leave the handle and context visible through the destroy callback. */
 object->dead=0;
 wdf_context_close1413(object->handle,&object->context);
 if(object->kind==WDF_OBJECT_MEMORY1413&&object->memory.tag)
  driver_pool_free1413(object->memory.buffer,object->memory.tag);
 if(object->kind==WDF_OBJECT_REQUEST1413&&object->request)free8(object->request);
 if(object->string.buffer)free8((void *)(uintptr_t)object->string.buffer);
 wdf_objects1413[object->slot]=0;
 free8(object);
}

static void wdf_collection_drop1413(wdf_object1413 *object,unsigned index){
 wdf_object1413 *member=wdf_object_find1413(object->items[index]);
 memmove(object->items+index,object->items+index+1,(object->count-index-1)*sizeof(*object->items));
 object->items[--object->count]=0;
 if(!member||!member->refs)fail8("Invalid private WDF collection reference.");
 member->refs--;
 wdf_object_finalize1413(member);
}

static void wdf_object_retire1413(wdf_object1413 *object){
 if(object->closing)return;
 object->closing=1;
 if(object->context.spec.cleanup){
  uintptr_t cleanup=object->context.spec.cleanup;
  object->context.spec.cleanup=0;
  ((void(MS*)(uint64_t))cleanup)(object->handle);
 }
 for(unsigned i=0;i<WDF_OBJECT_SLOTS1413;i++)
  if(wdf_objects1413[i]&&wdf_objects1413[i]->parent==object->handle)wdf_object_retire1413(wdf_objects1413[i]);
 while(object->count)wdf_collection_drop1413(object,object->count-1);
 object->dead=1;
 wdf_object_finalize1413(object);
}

static void wdf_object_close_children1413(uint64_t parent){
 if(!parent)return;
 for(unsigned i=0;i<WDF_OBJECT_SLOTS1413;i++)
  if(wdf_objects1413[i]&&wdf_objects1413[i]->parent==parent)wdf_object_retire1413(wdf_objects1413[i]);
}

static void MS wdf_object_delete1413(wdf1413_globals *globals,uint64_t handle){
 wdf_object1413 *object=wdf_object_find1413(handle);
 if(wdf_object_scope1413(globals)&&object&&object->kind!=WDF_OBJECT_LOCAL_TARGET1413&&
    (object->kind!=WDF_OBJECT_MEMORY1413||object->memory.tag))
  wdf_object_retire1413(object);
}

static wdf_object1413 *wdf_collection_live1413(wdf1413_globals *globals,uint64_t handle){
 wdf_object1413 *object=wdf_object_find1413(handle);
 return wdf_object_scope1413(globals)&&object&&object->kind==WDF_OBJECT_COLLECTION1413&&
        !object->closing?object:0;
}

static unsigned wdf_collection_reaches1413(const wdf_object1413 *object,uint64_t target,unsigned *seen){
 unsigned bit=1u<<object->slot;
 if(*seen&bit)return 0;
 *seen|=bit;
 if(object->handle==target)return 1;
 for(unsigned i=0;i<object->count;i++){
  const wdf_object1413 *child=wdf_object_find1413(object->items[i]);
  if(child&&wdf_collection_reaches1413(child,target,seen))return 1;
 }
 return 0;
}

static int32_t MS wdf_collection_add1413(wdf1413_globals *globals,uint64_t collection,uint64_t handle){
 wdf_object1413 *object=wdf_collection_live1413(globals,collection);
 wdf_object1413 *member=wdf_object_find1413(handle);
 unsigned seen=0;
 if(!object||!member||member->closing||wdf_collection_reaches1413(member,collection,&seen))
  return wdf_invalid1413;
 if(object->count==WDF_COLLECTION_SLOTS1413)return (int32_t)0xc000009au;
 object->items[object->count++]=handle;
 member->refs++;
 return 0;
}

static unsigned MS wdf_collection_count1413(wdf1413_globals *globals,uint64_t collection){
 const wdf_object1413 *object=wdf_collection_live1413(globals,collection);
 return object?object->count:0;
}

static uint64_t MS wdf_collection_item1413(wdf1413_globals *globals,uint64_t collection,unsigned index){
 const wdf_object1413 *object=wdf_collection_live1413(globals,collection);
 return object&&index<object->count?object->items[index]:0;
}

static uint64_t MS wdf_collection_first1413(wdf1413_globals *globals,uint64_t collection){
 return wdf_collection_item1413(globals,collection,0);
}

static uint64_t MS wdf_collection_last1413(wdf1413_globals *globals,uint64_t collection){
 const wdf_object1413 *object=wdf_collection_live1413(globals,collection);
 return object&&object->count?object->items[object->count-1]:0;
}

static void MS wdf_collection_remove_at1413(wdf1413_globals *globals,uint64_t collection,unsigned index){
 wdf_object1413 *object=wdf_collection_live1413(globals,collection);
 if(object&&index<object->count)wdf_collection_drop1413(object,index);
}

static void MS wdf_collection_remove1413(wdf1413_globals *globals,uint64_t collection,uint64_t handle){
 wdf_object1413 *object=wdf_collection_live1413(globals,collection);
 if(!object)return;
 for(unsigned i=0;i<object->count;i++)if(object->items[i]==handle){
  wdf_collection_drop1413(object,i);
  return;
 }
}

static uint64_t MS wdf_context_object1413(wdf1413_globals *globals,const void *data){
 if(!data||!wdf_object_scope1413(globals))return 0;
 if(data==wdf1413.device_context.data)return wdf1413.device_handle;
 if(data==wdf1413.request_context.data)return wdf1413.file.request;
 for(unsigned i=0;i<WDF_OBJECT_SLOTS1413;i++){
  const wdf_object1413 *object=wdf_objects1413[i];
  if(object&&object->context.data==data)return object->handle;
 }
 return 0;
}
