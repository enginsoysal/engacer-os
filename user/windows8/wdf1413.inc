/* Private KMDF 1.15 binding and lifecycle. Indices follow the published WDK table. */
enum { WDF1413_FUNCTIONS=444 };
typedef struct {
 uint32_t size;
 const uint16_t *component;
 uint32_t major,minor,build,count;
 const void *const **table;
 void *module;
} wdf1413_bind;
typedef struct {
 uint32_t size;
 uintptr_t add,unload;
 uint32_t flags,tag;
} wdf1413_driver_config;
typedef struct {
 uint64_t driver;
 uint32_t flags,tag;
 char name[32];
 uint8_t displace_unload;
} wdf1413_globals;
_Static_assert(sizeof(wdf1413_bind)==48&&sizeof(wdf1413_driver_config)==32&&
               sizeof(wdf1413_globals)==56,"Private x64 KMDF layouts");

enum {
 WDF_PNP_D0_ENTRY1413,WDF_PNP_POST_INTERRUPTS1413,WDF_PNP_D0_EXIT1413,WDF_PNP_PRE_INTERRUPTS1413,
 WDF_PNP_PREPARE1413,WDF_PNP_RELEASE1413,WDF_PNP_MANAGED_CLEANUP1413,WDF_PNP_MANAGED_FLUSH1413,
 WDF_PNP_MANAGED_INIT1413,WDF_PNP_MANAGED_SUSPEND1413,WDF_PNP_MANAGED_RESTART1413,
 WDF_PNP_SURPRISE1413,WDF_PNP_QUERY_REMOVE1413,WDF_PNP_QUERY_STOP1413,
 WDF_PNP_USAGE1413,WDF_PNP_RELATIONS1413,WDF_PNP_USAGE_EX1413,WDF_PNP_COUNT1413
};
typedef struct {
 uint32_t size;
 uintptr_t callbacks[WDF_PNP_COUNT1413];
} wdf1413_pnp_callbacks;
_Static_assert(sizeof(wdf1413_pnp_callbacks)==144,"KMDF 1.15 PnP callback layout");

typedef struct {
 uint32_t size;
 uintptr_t create,close,cleanup;
 uint32_t forward,file_class;
} wdf1413_file_config;
_Static_assert(sizeof(wdf1413_file_config)==40,"KMDF file object config layout");

typedef struct wdf1413_context_type {
 uint32_t size;
 const char *name;
 size_t bytes;
 const struct wdf1413_context_type *unique;
 uintptr_t get_unique;
} wdf1413_context_type;
typedef struct {
 uint32_t size;
 uintptr_t cleanup,destroy;
 uint32_t execution,synchronization;
 uint64_t parent;
 size_t override;
 const wdf1413_context_type *context;
} wdf1413_object_attributes;
typedef struct {
 const wdf1413_context_type *type;
 size_t bytes;
 uintptr_t cleanup,destroy;
} wdf1413_context_spec;
typedef struct {
 wdf1413_context_spec spec;
 void *data;
} wdf1413_context;
_Static_assert(sizeof(wdf1413_context_type)==40&&sizeof(wdf1413_object_attributes)==56,
               "KMDF typed context layouts");

static struct {
 wdm1413_driver_object *driver;
 const wdm1413_unicode_string *registry;
 const wdf1413_bind *binding;
 const void *const **table;
 wdf1413_globals **output;
 wdf1413_globals globals;
 uint64_t driver_handle,init_handle,device_handle,thread;
 uintptr_t add,unload;
 unsigned adding,idle_timeout,idle_holds;
 wdf1413_pnp_callbacks pnp;
 int32_t pnp_error;
 unsigned prepared,in_d0,managed;
 uint64_t raw_resources,translated_resources;
 wdf1413_file_config file_config;
 int32_t file_error;
 wdf1413_context device_context,request_context;
 wdf1413_context_spec request_spec;
 int32_t request_error,exclusive_error;
 unsigned exclusive,objects_closing;
 uint64_t default_queue,local_target;
 struct {
  uint64_t handle,request,owner,create_request;
  wdm1413_file_object *wdm_object;
  wdm1413_unicode_string name;
  int32_t status;
  unsigned completions;
 } file;
} wdf1413;
static uint64_t wdf_serial1413;
static const int32_t wdf_invalid1413=(int32_t)0xc000000du;
static const int32_t wdf_unsupported1413=(int32_t)0xc00000bbu;

static unsigned wdf_image_access1413(const void *p,size_t bytes,unsigned mask){
 const module141 *module=feature_module1413;
 uintptr_t address=(uintptr_t)p;
 if(!module||address<(uintptr_t)module->base)return 0;
 uint64_t offset=address-(uintptr_t)module->base;
 return offset<=module->size&&bytes<=module->size-offset&&interface_access1413(p,bytes,mask);
}

static unsigned wdf_registry_matches1413(const wdm1413_unicode_string *path){
 const wdm1413_unicode_string *owned=wdf1413.registry;
 if(!owned||!interface_access1413(path,sizeof(*path),1)||path->length!=owned->length||
    path->length>path->maximum_length||(path->length&1))return 0;
 const void *value=(const void *)(uintptr_t)path->buffer;
 return !path->length||(interface_access1413(value,path->length,1)&&
                        !memcmp(value,(const void *)(uintptr_t)owned->buffer,path->length));
}

static unsigned wdf_globals_live1413(const wdf1413_globals *globals){
 return wdf1413.binding&&globals==&wdf1413.globals;
}

static int32_t MS wdf_driver_create1413(wdf1413_globals *globals,wdm1413_driver_object *driver,
 const wdm1413_unicode_string *registry,const void *attributes,const wdf1413_driver_config *config,uint64_t *result){
 if(driver_execution_level1413()||!wdf_globals_live1413(globals)||driver!=wdf1413.driver||
    !wdf_registry_matches1413(registry)||!interface_access1413(config,sizeof(*config),1)||
    (result&&!interface_access1413(result,sizeof(*result),2)))return wdf_invalid1413;
 if(result)*result=0;
 if(config->size!=sizeof(*config)||wdf1413.driver_handle)return wdf_invalid1413;
 if(attributes||config->flags)return wdf_unsupported1413;
 if(!driver_callback1413(feature_module1413,config->add)||
    (config->unload&&!driver_callback1413(feature_module1413,config->unload)))return wdf_invalid1413;
 if(wdf_serial1413>UINT64_MAX-3)return (int32_t)0xc000009au;
 wdf1413.driver_handle=++wdf_serial1413;
 wdf1413.globals.driver=wdf1413.driver_handle;
 wdf1413.globals.tag=config->tag;
 wdf1413.add=config->add;
 wdf1413.unload=config->unload;
 if(result)*result=wdf1413.driver_handle;
 return 0;
}

#include "wdf-context1413.inc"

static int32_t MS wdf_device_create1413(wdf1413_globals *globals,uint64_t *init,
 const void *attributes,uint64_t *result){
 if(driver_execution_level1413()||!wdf_globals_live1413(globals)||!wdf1413.adding||
    !interface_access1413(init,sizeof(*init),3)||
    !interface_access1413(result,sizeof(*result),2)||init==result||
    !wdf1413.init_handle||*init!=wdf1413.init_handle)return wdf_invalid1413;
 if(wdf1413.pnp_error)return wdf1413.pnp_error;
 if(wdf1413.file_error)return wdf1413.file_error;
 if(wdf1413.request_error)return wdf1413.request_error;
 if(wdf1413.exclusive_error)return wdf1413.exclusive_error;
 wdf1413_context_spec spec;
 int32_t status=wdf_parse_attributes1413(attributes,&spec);
 if(status<0)return status;
 status=wdf_context_open1413(&wdf1413.device_context,&spec);
 if(status<0)return status;
 wdf1413.device_handle=++wdf_serial1413;
 wdf1413.init_handle=0;
 *init=0;
 *result=wdf1413.device_handle;
 return 0;
}

static wdm1413_driver_object *MS wdf_wdm_driver1413(wdf1413_globals *globals,uint64_t driver){
 return wdf_globals_live1413(globals)&&driver&&driver==wdf1413.driver_handle?wdf1413.driver:0;
}

static wdm1413_device_object *MS wdf_device_object1413(wdf1413_globals *globals,uint64_t device){
 return wdf_globals_live1413(globals)&&device&&device==wdf1413.device_handle?driver_device1413:0;
}

static wdm1413_device_object *MS wdf_physical_device1413(wdf1413_globals *globals,uint64_t device){
 return wdf_device_object1413(globals,device)?driver_usb_pdo1413:0;
}

typedef struct {
 uint32_t size,caps,dx_state,timeout,user_control,enabled,system_wake,timeout_type,exclude_cold;
} wdf1413_idle_settings;
_Static_assert(sizeof(wdf1413_idle_settings)==36,"KMDF 1.15 idle settings layout");

static int32_t wdf_idle_set_native1413(unsigned timeout){
 int64_t error=(int64_t)sys8(W8_SYS_USB_INTERFACE1413,W8_USB_INTERFACE_IDLE_TIMEOUT1413,
                            driver_usb_session1413,timeout,0,0);
 if(error==-50)return wdf_unsupported1413;
 if(error==-6)return (int32_t)0xc000009du;
 if(error==-5)return (int32_t)0xc0000022u;
 return error?(int32_t)0xc0000185u:0;
}

static int32_t MS wdf_assign_idle1413(wdf1413_globals *globals,uint64_t device,
                                    const wdf1413_idle_settings *settings){
 if(driver_execution_level1413()||!wdf_physical_device1413(globals,device)||
    !interface_access1413(settings,sizeof(*settings),1)||settings->size!=sizeof(*settings))
  return wdf_invalid1413;
 /* Driver-managed, non-waking S0 idle with a retained USB link and fixed timeout. */
 if(settings->caps!=1||settings->dx_state!=4||settings->user_control!=1||
    settings->enabled>1||settings->system_wake!=0||settings->timeout_type!=0||
    settings->exclude_cold!=1||(!settings->timeout&&settings->enabled))return wdf_unsupported1413;
 unsigned timeout=settings->enabled?settings->timeout:0;
 int32_t status=wdf_idle_set_native1413(wdf1413.idle_holds?0:timeout);
 if(status>=0)wdf1413.idle_timeout=timeout;
 return status;
}

static int32_t MS wdf_stop_idle1413(wdf1413_globals *globals,uint64_t device,uint8_t wait){
 if(driver_execution_level1413()||wait>1||!wdf_physical_device1413(globals,device)||
    __atomic_load_n(&wdf1413.thread,__ATOMIC_ACQUIRE)!=tid142())return wdf_invalid1413;
 if(wdf1413.idle_holds==UINT32_MAX)return (int32_t)0xc000009au;
 if(sys8(W8_SYS_USB_INTERFACE1413,W8_USB_INTERFACE_CURRENT1413,0,0,0,0)!=driver_usb_session1413)
  return (int32_t)0xc000009du;
 if(!wdf1413.idle_holds){
  int32_t status=wdf_idle_set_native1413(0);
  if(status<0)return status;
 }
 ++wdf1413.idle_holds;
 return 0;
}

static void MS wdf_resume_idle1413(wdf1413_globals *globals,uint64_t device){
 if(driver_execution_level1413()||!wdf_physical_device1413(globals,device)||
    __atomic_load_n(&wdf1413.thread,__ATOMIC_ACQUIRE)!=tid142()||!wdf1413.idle_holds)return;
 if(!--wdf1413.idle_holds&&wdf1413.idle_timeout){
  int32_t status=wdf_idle_set_native1413(wdf1413.idle_timeout);
  if(status<0&&status!=(int32_t)0xc000009du)fail8("Private WDF idle timeout restore failed.");
 }
}

static int32_t MS wdf_stop_idle_actual1413(wdf1413_globals *globals,uint64_t device,uint8_t wait,
 const void *tag,int32_t line,const char *file){
 (void)tag;(void)line;(void)file;
 return wdf_stop_idle1413(globals,device,wait);
}

static void MS wdf_resume_idle_actual1413(wdf1413_globals *globals,uint64_t device,
 const void *tag,int32_t line,const char *file){
 (void)tag;(void)line;(void)file;
 wdf_resume_idle1413(globals,device);
}

#include "wdf-object1413.inc"
#include "wdf-memory1413.inc"
#include "wdf-request1413.inc"
#include "wdf-work1413.inc"
#include "wdf-pnp1413.inc"
#include "wdf-file1413.inc"
#include "wdf-queue1413.inc"
#include "wdf-registry1413.inc"
#include "wdf-string1413.inc"
#include "wdf-usb1413.inc"
#include "wdf-usb-config1413.inc"
#include "wdf-usb-transfer1413.inc"

static const void *const wdf_table1413[WDF1413_FUNCTIONS]={
 [13]=(void *)wdf_collection_create1413,
 [14]=(void *)wdf_collection_count1413,
 [15]=(void *)wdf_collection_add1413,
 [16]=(void *)wdf_collection_remove1413,
 [17]=(void *)wdf_collection_remove_at1413,
 [18]=(void *)wdf_collection_item1413,
 [19]=(void *)wdf_collection_first1413,
 [20]=(void *)wdf_collection_last1413,
 [31]=(void *)wdf_device_object1413,
 [33]=(void *)wdf_physical_device1413,
 [42]=(void *)wdf_device_io_target1413,
 [46]=(void *)wdf_assign_idle1413,
 [48]=(void *)wdf_device_open_registry1413,
 [55]=(void *)wdf_set_pnp1413,
 [62]=(void *)wdf_set_exclusive1413,
 [71]=(void *)wdf_set_file_config1413,
 [72]=(void *)wdf_set_request_attributes1413,
 [75]=(void *)wdf_device_create1413,
 [88]=(void *)wdf_stop_idle1413,
 [89]=(void *)wdf_resume_idle1413,
 [92]=(void *)wdf_default_queue1413,
 [116]=(void *)wdf_driver_create1413,
 [118]=(void *)wdf_wdm_driver1413,
 [125]=(void *)wdf_fdo_open_registry1413,
 [137]=(void *)wdf_file_name1413,
 [139]=(void *)wdf_file_device1413,
 [140]=(void *)wdf_file_wdm_object1413,
 [152]=(void *)wdf_queue_create1413,
 [153]=(void *)wdf_queue_state1413,
 [154]=(void *)wdf_queue_start1413,
 [155]=(void *)wdf_queue_stop1413,
 [157]=(void *)wdf_queue_device1413,
 [164]=(void *)wdf_queue_purge1413,
 [171]=(void *)wdf_usb_target_start1413,
 [172]=(void *)wdf_usb_target_stop1413,
 [173]=(void *)wdf_usb_target_state1413,
 [174]=(void *)wdf_io_target_device1413,
 [178]=(void *)wdf_io_target_wdm1413,
 [179]=(void *)wdf_io_target_wdm1413,
 [192]=(void *)wdf_memory_create1413,
 [194]=(void *)wdf_memory_buffer1413,
 [197]=(void *)wdf_memory_copy_from1413,
 [202]=(void *)wdf_typed_context1413,
 [204]=(void *)wdf_context_object1413,
 [205]=(void *)wdf_object_reference1413,
 [206]=(void *)wdf_object_dereference1413,
 [207]=(void *)wdf_object_create1413,
 [208]=(void *)wdf_object_delete1413,
 [229]=(void *)wdf_registry_open_child1413,
 [231]=(void *)wdf_registry_close1413,
 [237]=(void *)wdf_registry_query_multi1413,
 [239]=(void *)wdf_registry_query_string1413,
 [240]=(void *)wdf_registry_query_ulong1413,
 [247]=(void *)wdf_request_create1413,
 [249]=(void *)wdf_request_reuse1413,
 [253]=(void *)wdf_usb_send_request1413,
 [254]=(void *)wdf_usb_request_status1413,
 [255]=(void *)wdf_mark_cancelable1413,
 [256]=(void *)wdf_unmark_cancelable1413,
 [257]=(void *)wdf_is_cancelled1413,
 [258]=(void *)wdf_usb_cancel_sent1413,
 [260]=(void *)wdf_usb_set_completion1413,
 [263]=(void *)wdf_complete1413,
 [265]=(void *)wdf_complete_info1413,
 [267]=(void *)wdf_control_input_memory1413,
 [268]=(void *)wdf_control_output_memory1413,
 [269]=(void *)wdf_control_input1413,
 [270]=(void *)wdf_control_output1413,
 [275]=(void *)wdf_control_set_information1413,
 [276]=(void *)wdf_control_get_information1413,
 [277]=(void *)wdf_create_request_file1413,
 [281]=(void *)wdf_control_forward1413,
 [282]=(void *)wdf_control_get_queue1413,
 [284]=(void *)wdf_stop_ack1413,
 [285]=(void *)wdf_request_irp1413,
 [304]=(void *)wdf_resource_count1413,
 [305]=(void *)wdf_resource_descriptor1413,
 [308]=(void *)wdf_string_create1413,
 [309]=(void *)wdf_string_get1413,
 [322]=(void *)wdf_usb_create1413,
 [323]=(void *)wdf_usb_information1413,
 [324]=(void *)wdf_usb_device_descriptor1413,
 [325]=(void *)wdf_usb_config_descriptor1413,
 [329]=(void *)wdf_usb_interfaces1413,
 [330]=(void *)wdf_usb_select1413,
 [341]=(void *)wdf_usb_pipe_info1413,
 [342]=(void *)wdf_usb_pipe_in1413,
 [343]=(void *)wdf_usb_pipe_out1413,
 [345]=(void *)wdf_usb_allow_short_buffer1413,
 [346]=(void *)wdf_usb_pipe_write1413,
 [347]=(void *)wdf_usb_format_write1413,
 [348]=(void *)wdf_usb_pipe_read1413,
 [349]=(void *)wdf_usb_format_read1413,
 [357]=(void *)wdf_usb_interface_number1413,
 [358]=(void *)wdf_usb_interface_endpoints1413,
 [359]=(void *)wdf_usb_interface_descriptor1413,
 [362]=(void *)wdf_usb_get_interface1413,
 [363]=(void *)wdf_usb_setting1413,
 [364]=(void *)wdf_usb_pipe_count1413,
 [365]=(void *)wdf_usb_get_pipe1413,
 [379]=(void *)wdf_work_create1413,
 [380]=(void *)wdf_work_enqueue1413,
 [381]=(void *)wdf_work_parent1413,
 [382]=(void *)wdf_work_flush1413,
 [386]=(void *)wdf_usb_setting_count1413,
 [393]=(void *)wdf_mark_cancelable_ex1413,
 [420]=(void *)wdf_io_target_purge1413,
 [421]=(void *)wdf_usb_create_configured1413,
 [438]=(void *)wdf_stop_idle_actual1413,
 [439]=(void *)wdf_resume_idle_actual1413
};

static int32_t MS wdf_bind1413(wdm1413_driver_object *driver,const wdm1413_unicode_string *registry,
                             const wdf1413_bind *info,wdf1413_globals **globals){
 static const uint16_t component[]=u"KmdfLibrary";
 if(driver_execution_level1413()||driver!=wdf1413.driver||!driver||!wdf_registry_matches1413(registry)||
    wdf1413.binding||!wdf_image_access1413(info,sizeof(*info),1)||
    !wdf_image_access1413(globals,sizeof(*globals),2))return wdf_invalid1413;
 if(info->size!=sizeof(*info)||info->major!=1||info->minor!=15||info->build||
    info->count!=WDF1413_FUNCTIONS)return (int32_t)0xc0000059u;
 if(!wdf_image_access1413(info->component,sizeof(component),1)||
    memcmp(info->component,component,sizeof(component))||
    !wdf_image_access1413(info->table,sizeof(*info->table),2)||info->table==(void*)globals)
  return wdf_invalid1413;
 wdf1413.binding=info;
 wdf1413.thread=tid142();
 wdf1413.table=info->table;
 wdf1413.output=globals;
 const char *name=feature_module1413->name;
 for(unsigned i=0;i<sizeof(wdf1413.globals.name)-1&&name[i];++i)wdf1413.globals.name[i]=name[i];
 *wdf1413.table=wdf_table1413;
 *globals=&wdf1413.globals;
 return 0;
}

#include "wdf-class1413.inc"

static void wdf_revoke1413(void){
 wdf_class_close1413();
 if(wdf_image_access1413(wdf1413.table,sizeof(*wdf1413.table),2))*wdf1413.table=0;
 if(wdf_image_access1413(wdf1413.output,sizeof(*wdf1413.output),2))*wdf1413.output=0;
 wdf1413.binding=0;
 wdf1413.table=0;
 wdf1413.output=0;
 memset(&wdf1413.globals,0,sizeof(wdf1413.globals));
}

static int32_t MS wdf_unbind1413(const wdm1413_unicode_string *registry,
                                const wdf1413_bind *info,wdf1413_globals *globals){
 if(driver_execution_level1413()||!wdf_globals_live1413(globals)||!wdf_registry_matches1413(registry)||
    info!=wdf1413.binding||wdf1413.driver_handle||wdf_class1413.busy)return wdf_invalid1413;
 wdf_revoke1413();
 return 0;
}

static int32_t wdf_add_device1413(void){
 if(!wdf1413.binding)return 0;
 if(!wdf1413.driver_handle||!driver_usb_pdo1413)return wdf_unsupported1413;
 wdf1413.init_handle=++wdf_serial1413;
 wdf1413.adding=1;
 int32_t status=((int32_t (MS *)(uint64_t,uint64_t))wdf1413.add)(wdf1413.driver_handle,wdf1413.init_handle);
 wdf1413.adding=0;
 wdf1413.init_handle=0;
 if(status<0)return status;
 if(!wdf1413.device_handle)return wdf_invalid1413;
 status=wdf_pnp_start1413();
 if(status>=0)wdf_work_drain1413(0);
 return status;
}

static void wdf_release_objects1413(void){
 wdf1413.objects_closing=1;
 if(wdf1413.idle_timeout||wdf1413.idle_holds)(void)wdf_idle_set_native1413(0);
 wdf1413.idle_timeout=wdf1413.idle_holds=0;
 wdf_object_close_children1413(wdf1413.driver_handle);
 wdf_registry_close_all1413();
 wdf1413.driver_handle=0;
 wdf1413.device_handle=0;
 wdf1413.globals.driver=0;
 wdf1413.objects_closing=0;
}

static void wdf_unload1413(void){
 wdf_work_drain1413(0);
 wdf_pnp_stop1413();
 wdf_work_drain1413(0);
 wdf1413.objects_closing=1;
 if(wdf1413.device_handle){
  wdf_object_close_children1413(wdf1413.device_handle);
  wdf_context_close1413(wdf1413.device_handle,&wdf1413.device_context);
  wdf1413.device_handle=0;
 }
 if(wdf1413.driver_handle&&wdf1413.unload)
  ((void (MS *)(uint64_t))wdf1413.unload)(wdf1413.driver_handle);
 wdf_release_objects1413();
}

static int32_t MS wdf_entry_failure1413(const wdf1413_bind *info,wdf1413_globals *globals){
 if(driver_execution_level1413()||!wdf_globals_live1413(globals)||info!=wdf1413.binding||
    wdf1413.adding||wdf1413.device_handle)return wdf_invalid1413;
 /* Failed initialization discards provisional objects before VersionUnbind. */
 wdf_release_objects1413();
 return 0;
}

typedef struct {
 const uint8_t *type;
 uint32_t size;
 int32_t (MS *notify)(const wdf1413_bind *,wdf1413_globals *);
} wdf1413_entry_failure_interface;
_Static_assert(sizeof(wdf1413_entry_failure_interface)==24,"WDF loader entry failure interface");

static int32_t MS wdf_query_loader1413(wdf1413_entry_failure_interface *query){
 /* GUID_WDF_LOADER_INTERFACE_DRIVER_ENTRY_FAILURE, little-endian first fields. */
 static const uint8_t type[16]={0xc5,0x3f,0xd8,0x91,0x6f,0x3d,0x6d,0x4e,
                               0xb6,0x9e,0x0e,0xa2,0x6c,0xd3,0x82,0xe7};
 if(driver_execution_level1413()||!interface_access1413(query,12,1)||
    !interface_access1413(query->type,sizeof(type),1))return wdf_invalid1413;
 if(memcmp(query->type,type,sizeof(type)))return (int32_t)0xc00002b9u;
 if(query->size!=sizeof(*query)||!interface_access1413(query,sizeof(*query),2))
  return wdf_invalid1413;
 query->notify=wdf_entry_failure1413;
 return 0;
}
