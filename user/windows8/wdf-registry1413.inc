/* Private WDF registry handles wrap only the current app's kernel capabilities. */
enum { WDF_REGISTRY_KEYS1413=8 };
static struct { uint64_t handle,capability; } wdf_registry_keys1413[WDF_REGISTRY_KEYS1413];

static int32_t wdf_registry_status1413(int64_t error){
 switch(error){
 case 0:return 0;
 case -2:return (int32_t)0xc0000034u;
 case -5:return (int32_t)0xc0000022u;
 case -6:return (int32_t)0xc0000008u;
 case -8:return (int32_t)0xc000009au;
 case -13:return (int32_t)0xc000003eu;
 case -234:return (int32_t)0xc0000023u;
 case -998:return (int32_t)0xc0000005u;
 default:return (int32_t)0xc0000185u;
 }
}

static WCHAR *wdf_registry_hex1413(WCHAR *out,uint32_t number,unsigned digits){
 static const WCHAR chars[]=u"0123456789ABCDEF";
 while(digits)*out++=chars[(number>>(4*--digits))&15];
 return out;
}

static void wdf_registry_usb_path1413(WCHAR *path,const w8_usb_interface1413 *identity){
 static const WCHAR prefix[]=u"Software\\Engacer\\Devices\\USB\\";
 memcpy(path,prefix,sizeof(prefix)-sizeof(*prefix));
 WCHAR *out=path+sizeof(prefix)/sizeof(*prefix)-1;
 out=wdf_registry_hex1413(out,identity->controller_bdf,8);
 out=wdf_registry_hex1413(out,identity->port,8);
 out=wdf_registry_hex1413(out,identity->route,8);
 *out++='\\';
 out=wdf_registry_hex1413(out,identity->vendor,4);
 out=wdf_registry_hex1413(out,identity->product,4);
 out=wdf_registry_hex1413(out,identity->revision,4);
 out=wdf_registry_hex1413(out,identity->interface_number,2);
 for(unsigned i=0;i<identity->serial_units;i++){
  if(!(i%32))*out++='\\';
  out=wdf_registry_hex1413(out,identity->serial[i],4);
 }
 *out=0;
}

static int32_t driver_registry_device_path1413(uint64_t session,WCHAR *path){
 w8_usb_interface1413 identity;
 if(!session||(int64_t)sys8(W8_SYS_USB_INTERFACE1413,W8_USB_INTERFACE_QUERY1413,
                           session,(uintptr_t)&identity,sizeof(identity),0))
  return (int32_t)0xc000009du;
 if(identity.serial_units>W8_USB_SERIAL_MAX1413)return wdf_invalid1413;
 wdf_registry_usb_path1413(path,&identity);
 return 0;
}

static unsigned wdf_registry_read_access1413(unsigned access){
 if(access&0x80000000u)access=(access&~0x80000000u)|0x20019u;
 if(!access||(access&~0x1f0019u))return 0;
 /* Standard-only requests obtain the private read view. Specific
  * access bits remain limited to the requested registry operations. */
 return (access&0x19u)?access&0x20019u:0x20019u;
}

static int32_t wdf_registry_open_capability1413(unsigned operation,uint64_t parent,
 const WCHAR *path,unsigned access,uint64_t *result){
 unsigned slot=0;
 while(slot<WDF_REGISTRY_KEYS1413&&wdf_registry_keys1413[slot].handle)slot++;
 if(slot==WDF_REGISTRY_KEYS1413||wdf_serial1413==UINT64_MAX)return (int32_t)0xc000009au;
 w8_registry_request143 request={.root=parent,.name=(uintptr_t)path,.access=access};
 w8_registry_result143 opened={0};
 int64_t error=driver_config_registry1413(operation,&request,&opened);
 if(error)return wdf_registry_status1413(error);
 wdf_registry_keys1413[slot].capability=opened.handle;
 *result=wdf_registry_keys1413[slot].handle=++wdf_serial1413;
 return 0;
}

static int32_t wdf_registry_open_device1413(unsigned key_type,unsigned access,
                                             const void *attributes,uint64_t *result){
 if(!interface_access1413(result,sizeof(*result),2))return wdf_invalid1413;
 *result=0;
 if(key_type!=1||attributes)return wdf_unsupported1413;
 access=wdf_registry_read_access1413(access);
 if(!access)return (int32_t)0xc0000022u;
 WCHAR path[600];
 int32_t status=driver_registry_device_path1413(driver_usb_session1413,path);
 if(status)return status;
 /* Enumeration provisions a persistent, initially empty private key. */
 return wdf_registry_open_capability1413(2,0x80000001u,path,access,result);
}

static int32_t MS wdf_fdo_open_registry1413(wdf1413_globals *globals,uint64_t init,
 unsigned type,unsigned access,const void *attributes,uint64_t *result){
 if(driver_execution_level1413()||!wdf_globals_live1413(globals)||!wdf1413.adding||
    !init||init!=wdf1413.init_handle)return wdf_invalid1413;
 return wdf_registry_open_device1413(type,access,attributes,result);
}

static int32_t MS wdf_device_open_registry1413(wdf1413_globals *globals,uint64_t device,
 unsigned type,unsigned access,const void *attributes,uint64_t *result){
 if(driver_execution_level1413()||!wdf_physical_device1413(globals,device))return wdf_invalid1413;
 return wdf_registry_open_device1413(type,access,attributes,result);
}

static unsigned wdf_registry_slot1413(uint64_t handle){
 unsigned slot=0;
 while(slot<WDF_REGISTRY_KEYS1413&&handle!=wdf_registry_keys1413[slot].handle)slot++;
 return handle?slot:WDF_REGISTRY_KEYS1413;
}

static unsigned wdf_registry_copy_name1413(const wdm1413_unicode_string *name,WCHAR *terminated){
 if(!interface_access1413(name,sizeof(*name),1)||(name->length&1)||
    name->length>name->maximum_length||name->length>=512)return 0;
 const void *text=(const void *)(uintptr_t)name->buffer;
 if(name->length){
  if(!interface_access1413(text,name->length,1))return 0;
  memcpy(terminated,text,name->length);
 }
 unsigned units=name->length/2;
 for(unsigned i=0;i<units;i++)if(!terminated[i])return 0;
 terminated[units]=0;
 return 1;
}

static int32_t MS wdf_registry_open_child1413(wdf1413_globals *globals,uint64_t parent,
 const wdm1413_unicode_string *name,unsigned access,const void *attributes,uint64_t *result){
 if(!wdf_object_scope1413(globals)||!interface_access1413(result,sizeof(*result),2))
  return wdf_invalid1413;
 *result=0;
 if(!parent||attributes)return wdf_unsupported1413;
 unsigned slot=wdf_registry_slot1413(parent);
 if(slot==WDF_REGISTRY_KEYS1413)return (int32_t)0xc0000008u;
 access=wdf_registry_read_access1413(access);
 if(!access)return (int32_t)0xc0000022u;
 WCHAR path[256];
 if(!wdf_registry_copy_name1413(name,path)||!path[0])return wdf_invalid1413;
 const WCHAR *segment=path;
 for(const WCHAR *unit=path;;unit++){
  if(*unit=='/')return wdf_invalid1413;
  if(*unit&&*unit!='\\')continue;
  if(unit==segment||(segment[0]=='.'&&
     (unit-segment==1||(unit-segment==2&&segment[1]=='.'))))return wdf_invalid1413;
  if(!*unit)break;
  segment=unit+1;
 }
 return wdf_registry_open_capability1413(1,wdf_registry_keys1413[slot].capability,path,access,result);
}

static void wdf_registry_close_slot1413(unsigned slot){
 w8_registry_request143 request={.root=wdf_registry_keys1413[slot].capability};
 if(driver_config_registry1413(5,&request,0))fail8("Private WDF registry capability could not close.");
 wdf_registry_keys1413[slot].handle=wdf_registry_keys1413[slot].capability=0;
}

static void MS wdf_registry_close1413(wdf1413_globals *globals,uint64_t handle){
 if(driver_execution_level1413()||!wdf_globals_live1413(globals))return;
 unsigned slot=wdf_registry_slot1413(handle);
 if(slot<WDF_REGISTRY_KEYS1413)wdf_registry_close_slot1413(slot);
}

static void wdf_registry_close_all1413(void){
 for(unsigned slot=0;slot<WDF_REGISTRY_KEYS1413;slot++)
  if(wdf_registry_keys1413[slot].handle)wdf_registry_close_slot1413(slot);
}

static int32_t wdf_registry_read1413(wdf1413_globals *globals,uint64_t handle,
 const wdm1413_unicode_string *name,void *data,uint32_t bytes,w8_registry_result143 *result){
 if(driver_execution_level1413()||!wdf_globals_live1413(globals))return wdf_invalid1413;
 unsigned slot=wdf_registry_slot1413(handle);
 if(slot==WDF_REGISTRY_KEYS1413)return (int32_t)0xc0000008u;
 WCHAR terminated[256];
 if(!wdf_registry_copy_name1413(name,terminated))return wdf_invalid1413;
 w8_registry_request143 request={.root=wdf_registry_keys1413[slot].capability,
  .name=(uintptr_t)terminated,.data=(uintptr_t)data,.bytes=bytes};
 return wdf_registry_status1413(driver_config_registry1413(4,&request,result));
}

static int32_t MS wdf_registry_query_ulong1413(wdf1413_globals *globals,uint64_t handle,
 const wdm1413_unicode_string *name,uint32_t *value){
 if(!interface_access1413(value,sizeof(*value),2))return wdf_invalid1413;
 uint32_t data=0;
 w8_registry_result143 result={0};
 int32_t status=wdf_registry_read1413(globals,handle,name,&data,sizeof(data),&result);
 if(status<0)return status;
 if(result.type!=4||result.bytes!=sizeof(data))return (int32_t)0xc0000024u;
 *value=data;
 return 0;
}
