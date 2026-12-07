/* One class provider and one client per private driver lifetime. Provider code
 * must reside in the admitted image. There is no system-wide class loader. */
enum { WDF_CLASS_NAME1413=64, WDF_CLASS_SLOTS1413=64 };
typedef struct {
 uint32_t size;
 const uint16_t *name;
 uint32_t major,minor,build;
 void **table;
 uint32_t count;
 void *context;
 uintptr_t client_bind,client_unbind;
 uint64_t module;
} wdf_class_client1413;

typedef struct {
 uint32_t size,major,minor,build;
 int32_t (MS *initialize)(void);
 void (MS *deinitialize)(void);
 int32_t (MS *bind)(wdf_class_client1413 *,wdf1413_globals **);
 void (MS *unbind)(wdf_class_client1413 *,wdf1413_globals *);
} wdf_class_provider1413;

_Static_assert(sizeof(wdf_class_client1413)==80&&sizeof(wdf_class_provider1413)==48,
               "WDF class library x64 ABI");
static struct {
 wdf_class_provider1413 provider;
 uint16_t name[WDF_CLASS_NAME1413];
 unsigned busy, registered;
 wdf_class_client1413 *client;
 void **table;
 unsigned count;
 wdf1413_globals *globals;
} wdf_class1413;

static int32_t MS wdf_class_register1413(const wdf_class_provider1413 *provider,
 const wdm1413_unicode_string *source,const wdm1413_unicode_string *object){
 if(driver_execution_level1413()||wdf_class1413.busy||wdf_class1413.registered||
    !wdf_image_access1413(provider,sizeof(*provider),1)||provider->size!=sizeof(*provider)||
    !interface_access1413(source,sizeof(*source),1)||!interface_access1413(object,sizeof(*object),1))
  return wdf_invalid1413;
 const uint16_t *name=(const void *)(uintptr_t)source->buffer;
 const uint16_t *object_name=(const void *)(uintptr_t)object->buffer;
 if(!source->length||(source->length&1)||source->length>source->maximum_length||
    source->length>=sizeof(wdf_class1413.name)||!interface_access1413(name,source->length,1)||
    !object->length||(object->length&1)||object->length>object->maximum_length||
    !interface_access1413(object_name,object->length,1))return wdf_invalid1413;
 unsigned length=source->length/2;
 for(unsigned i=0;i<length;i++)if(!name[i]||name[i]=='/'||name[i]=='\\')return wdf_invalid1413;
 wdf_class_provider1413 local=*provider;
 if(!driver_callback1413(feature_module1413,(uintptr_t)local.initialize)||
    !driver_callback1413(feature_module1413,(uintptr_t)local.deinitialize)||
    !driver_callback1413(feature_module1413,(uintptr_t)local.bind)||
    !driver_callback1413(feature_module1413,(uintptr_t)local.unbind))return wdf_invalid1413;
 memcpy(wdf_class1413.name,name,source->length);
 wdf_class1413.busy=1;
 int32_t result=local.initialize();
 wdf_class1413.busy=0;
 if(result<0){memset(wdf_class1413.name,0,sizeof(wdf_class1413.name));return result;}
 wdf_class1413.provider=local;
 wdf_class1413.registered=1;
 return result;
}

static int32_t MS wdf_class_bind1413(const wdf1413_bind *binding,wdf1413_globals *globals,
 wdf_class_client1413 *client){
 if(driver_execution_level1413()||!wdf_globals_live1413(globals)||binding!=wdf1413.binding||
    wdf_class1413.busy||wdf_class1413.client||!wdf_image_access1413(client,sizeof(*client),3)||
    client->size!=sizeof(*client)||client->module)return wdf_invalid1413;
 if(!wdf_class1413.registered)return (int32_t)0xc0000034u;
 unsigned name_matches=0;
 for(unsigned i=0;i<WDF_CLASS_NAME1413;i++){
  const uint16_t *unit=client->name+i;
  if(!wdf_image_access1413(unit,sizeof(*unit),1))return wdf_invalid1413;
  if(*unit!=wdf_class1413.name[i])break;
  if(!*unit){name_matches=1;break;}
 }
 if(!name_matches)return (int32_t)0xc0000034u;
 if(client->major!=wdf_class1413.provider.major||client->minor!=wdf_class1413.provider.minor||
    client->build!=wdf_class1413.provider.build)return (int32_t)0xc0000059u;
 void **table=client->table;
 unsigned count=client->count;
 if(!count||count>WDF_CLASS_SLOTS1413||!wdf_image_access1413(table,count*sizeof(*table),3))
  return wdf_invalid1413;
 void *saved[WDF_CLASS_SLOTS1413];
 memcpy(saved,table,count*sizeof(*table));
 wdf1413_globals *class_globals=globals;
 wdf_class1413.busy=1;
 int32_t result=wdf_class1413.provider.bind(client,&class_globals);
 if(result>=0){
  unsigned valid=client->table==table&&client->count==count;
  for(unsigned i=0;i<count&&valid;i++)
   valid=driver_callback1413(feature_module1413,(uintptr_t)table[i]);
  if(!valid){
   wdf_class1413.provider.unbind(client,class_globals);
   result=wdf_invalid1413;
  }
 }
 wdf_class1413.busy=0;
 if(result<0){
  memcpy(table,saved,count*sizeof(*table));
  return result;
 }
 wdf_class1413.client=client;
 wdf_class1413.table=table;
 wdf_class1413.count=count;
 wdf_class1413.globals=class_globals;
 client->module=1;
 return result;
}

static void wdf_class_detach1413(void){
 wdf_class_client1413 *client=wdf_class1413.client;
 if(!client)return;
 wdf_class1413.client=0;
 wdf_class1413.busy=1;
 wdf_class1413.provider.unbind(client,wdf_class1413.globals);
 memset(wdf_class1413.table,0,wdf_class1413.count*sizeof(*wdf_class1413.table));
 client->module=0;
 wdf_class1413.busy=0;
}

static void MS wdf_class_unbind1413(const wdf1413_bind *binding,wdf1413_globals *globals,
 wdf_class_client1413 *client){
 if(!driver_execution_level1413()&&wdf_globals_live1413(globals)&&binding==wdf1413.binding&&
    !wdf_class1413.busy&&client==wdf_class1413.client)wdf_class_detach1413();
}

static void wdf_class_close1413(void){
 wdf_class_detach1413();
 wdf_class1413.busy=1;
 if(wdf_class1413.registered)wdf_class1413.provider.deinitialize();
 memset(&wdf_class1413,0,sizeof(wdf_class1413));
}
