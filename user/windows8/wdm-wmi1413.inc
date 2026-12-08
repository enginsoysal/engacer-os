/* Private synchronous WMI registration for the admitted WDM device. */
enum {
 WMI_REGISTER1413=1,WMI_DEREGISTER1413,WMI_REREGISTER1413,WMI_UPDATE1413,
 WMI_REGINFO_EX1413=0x0b,WMI_SYSTEM_CONTROL1413=0x17,WMI_BUFFER1413=4096,
 WMI_INSTANCE_LIST1413=4,WMI_INSTANCE_BASENAME1413=8,WMI_INSTANCE_PDO1413=0x20
};
typedef struct {
 uint8_t guid[16];
 uint32_t flags,instances;
 uint64_t instance_info;
} driver_wmi_guid1413;
typedef struct {
 uint32_t size,next,registry_path,mof_resource,count;
 driver_wmi_guid1413 guids[];
} driver_wmi_registration1413;
_Static_assert(sizeof(driver_wmi_guid1413)==32,"WMI registration GUID size");
_Static_assert(offsetof(driver_wmi_registration1413,guids)==24,"WMI registration GUID offset");

static struct {
 const module141 *module;
 wdm1413_driver_object *driver;
 void *registration;
 unsigned owner,querying;
} driver_wmi1413;

static void driver_wmi_open1413(const module141 *module,wdm1413_driver_object *driver){
 driver_wmi1413.module=module;
 driver_wmi1413.driver=driver;
 driver_wmi1413.owner=tid142();
}

static void driver_wmi_close1413(void){
 if(driver_wmi1413.registration)free8(driver_wmi1413.registration);
 memset(&driver_wmi1413,0,sizeof(driver_wmi1413));
}

static uint32_t MS driver_wmi_provider1413(const wdm1413_device_object *device){
 if(!device||device!=driver_device1413||!driver_wmi1413.module)return 0;
 uint64_t address=(uintptr_t)device;
 return (uint32_t)(address^(address>>32));
}

static int32_t MS driver_wmi_write_event1413(const void *event){
 if(!event)return (int32_t)0xc000000du;
 /* This runtime has no user-mode WMI event consumer. The Windows failure
  * contract leaves the event buffer under the caller's ownership. */
 return (int32_t)0xc0000001u;
}

/* Registration name data contains a uint16_t byte count followed by UTF-16. */
static unsigned driver_wmi_string1413(const void *buffer,unsigned offset,unsigned size){
 if((offset&1)||offset>size||size-offset<2)return 0;
 uint16_t bytes=0;
 memcpy(&bytes,(const uint8_t *)buffer+offset,2);
 return !(bytes&1)&&bytes<=size-offset-2 ? 2u+bytes : 0;
}

static int32_t driver_wmi_validate1413(const driver_wmi_registration1413 *registration,unsigned bytes){
 const unsigned header=offsetof(driver_wmi_registration1413,guids);
 const int32_t bad=(int32_t)0xc000003eu,unsupported=(int32_t)0xc00000bbu;
 if(bytes<header||registration->size<header||registration->size>bytes||
    registration->count>(registration->size-header)/sizeof(driver_wmi_guid1413))
  return bad;
 if(registration->next)return unsupported;
 unsigned end=header+registration->count*sizeof(driver_wmi_guid1413);
 unsigned strings[]={registration->registry_path,registration->mof_resource};
 for(unsigned i=0;i<2;++i){
  if(strings[i]&&(strings[i]<end||!driver_wmi_string1413(registration,strings[i],registration->size)))
   return bad;
 }
 for(unsigned i=0;i<registration->count;++i){
  const driver_wmi_guid1413 *entry=registration->guids+i;
  unsigned kind=entry->flags&(WMI_INSTANCE_LIST1413|WMI_INSTANCE_BASENAME1413|WMI_INSTANCE_PDO1413);
  if(kind==WMI_INSTANCE_PDO1413||entry->flags&0x10000u)return unsupported;
  if(!kind)continue;
  if(kind!=WMI_INSTANCE_LIST1413&&kind!=WMI_INSTANCE_BASENAME1413)return bad;
  if(entry->instance_info<end||entry->instance_info>registration->size||!entry->instances)return bad;
  unsigned cursor=(unsigned)entry->instance_info;
  unsigned names=kind==WMI_INSTANCE_LIST1413?entry->instances:1;
  for(unsigned j=0;j<names;++j){
   unsigned length=driver_wmi_string1413(registration,cursor,registration->size);
   if(!length)return bad;
   cursor+=length;
  }
 }
 return 0;
}

static int32_t MS driver_wmi_control1413(wdm1413_device_object *device,unsigned action){
 const int32_t invalid=(int32_t)0xc000000du,unsupported=(int32_t)0xc00000bbu;
 if(!device||device!=driver_device1413||!driver_wmi1413.module||
    driver_wmi1413.owner!=tid142()||driver_execution_level1413()||action<WMI_REGISTER1413||action>WMI_UPDATE1413)
  return invalid;
 if(driver_wmi1413.querying)return (int32_t)0xc000009eu;
 if(action==WMI_UPDATE1413)return unsupported;
 if(action==WMI_DEREGISTER1413){
  if(!driver_wmi1413.registration)return (int32_t)0xc0000225u;
  free8(driver_wmi1413.registration);
  driver_wmi1413.registration=0;
  return 0;
 }
 if(action==WMI_REGISTER1413&&driver_wmi1413.registration)return (int32_t)0xc0000035u;
 if(action==WMI_REREGISTER1413&&!driver_wmi1413.registration)return (int32_t)0xc0000225u;
 if(driver_device_closing1413)return (int32_t)0xc0000056u;
 uint64_t target=driver_wmi1413.driver->major_function[WMI_SYSTEM_CONTROL1413];
 if(!driver_callback1413(driver_wmi1413.module,target))return unsupported;
 void *buffer=alloc8(WMI_BUFFER1413);
 if(!buffer)return (int32_t)0xc000009au;
 memset(buffer,0,WMI_BUFFER1413);
 unsigned stacks_count=driver_usb_pdo1413?2:1;
 wdm1413_io_stack stacks[2]={0};
 wdm1413_io_stack *stack=&stacks[stacks_count-1];
 *stack=(wdm1413_io_stack){.major_function=WMI_SYSTEM_CONTROL1413,.minor_function=WMI_REGINFO_EX1413,
  .parameters.wmi={.provider_id=(uintptr_t)device,.buffer_size=WMI_BUFFER1413,.buffer=(uintptr_t)buffer},
  .device_object=(uintptr_t)device};
 wdm1413_irp request={.type=6,.size=sizeof(request),.stack_count=stacks_count,
  .current_location=stacks_count,.current_stack=(uintptr_t)stack,
  .io_status.result.status=unsupported};
 driver_wmi1413.querying=1;
 lock_enter142(&driver_request_lock1413);
 driver_wmi_request1413=&request;
 driver_wmi_completions1413=0;
 lock_leave142(&driver_request_lock1413);
 int32_t status=((int32_t(MS*)(wdm1413_device_object *,wdm1413_irp *))(uintptr_t)target)(device,&request);
 lock_enter142(&driver_request_lock1413);
 unsigned completions=driver_wmi_completions1413;
 driver_wmi_request1413=0;
 lock_leave142(&driver_request_lock1413);
 driver_wmi1413.querying=0;
 if(status==0x103||(stack->control&1))fail8("Pending private WMI registration cannot outlive the dispatch.");
 if(completions!=1||status!=request.io_status.result.status||request.io_status.information>WMI_BUFFER1413)
  status=(int32_t)0xc000003eu;
 else if(!status)status=driver_wmi_validate1413(buffer,(unsigned)request.io_status.information);
 if(status){
  free8(buffer);
  return status;
 }
 if(driver_wmi1413.registration)free8(driver_wmi1413.registration);
 driver_wmi1413.registration=buffer;
 return 0;
}
