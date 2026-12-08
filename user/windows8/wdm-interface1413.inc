/* Private WDM interface registration and typed properties for live USB PDOs. */
#include <engine/sha256.h>

static const uint16_t interface_link_prefix1413[]=u"\\??\\EngacerUsb#";
static const uint16_t interface_path_prefix1413[]=u"Software\\Engacer\\DeviceInterfaces\\";
enum {
 IF1413_LINK_UNITS=sizeof(interface_link_prefix1413)/2+64,
 IF1413_KEY_UNITS=sizeof(interface_path_prefix1413)/2+64,
 IF1413_DATA=512,IF1413_SLOTS=4,
 IF1413_STRING_TAG=0x33314955
};
typedef struct {
 uint32_t type,size;
 uint8_t bytes[IF1413_DATA];
} interface_value1413;
typedef struct {
 unsigned live;
 wdm1413_property_key key;
 uint32_t locale;
 interface_value1413 value;
} interface_property1413;
typedef struct {
 uint16_t link[IF1413_LINK_UNITS],path[IF1413_KEY_UNITS];
 uint8_t class_id[16];
 unsigned enabled;
 interface_property1413 properties[8];
} interface_registration1413;
static interface_registration1413 *driver_interfaces1413;
static lock142 driver_interfaces_lock1413;

static const int32_t if_invalid1413=(int32_t)0xc000000du;
static const int32_t if_missing1413=(int32_t)0xc0000034u;
static const int32_t if_small1413=(int32_t)0xc0000023u;
static const int32_t if_full1413=(int32_t)0xc000009au;
static const int32_t if_removed1413=(int32_t)0xc000009du;

static unsigned interface_access1413(const void *p,size_t bytes,unsigned mask){
 return p&&!sys8(W8_SYS_ACCESS,(uintptr_t)p,bytes,mask,0,0);
}

static unsigned interface_identity1413(w8_usb_interface1413 *identity){
 return driver_usb_session1413&&!sys8(W8_SYS_USB_INTERFACE1413,W8_USB_INTERFACE_QUERY1413,
    driver_usb_session1413,(uintptr_t)identity,sizeof(*identity),0);
}

static void interface_hex1413(uint16_t *out,const uint8_t *bytes,unsigned count){
 static const char digits[]="0123456789ABCDEF";
 for(unsigned i=0;i<count;++i){
  out[2*i]=(uint16_t)digits[bytes[i]>>4];
  out[2*i+1]=(uint16_t)digits[bytes[i]&15u];
 }
 out[2*count]=0;
}

static int64_t interface_registry1413(unsigned operation,w8_registry_request143 *request,
                                     w8_registry_result143 *result){
 request->result=(uintptr_t)result;
 return (int64_t)sys8(W8_SYS_REGISTRY143,operation,(uintptr_t)request,0,0,0);
}

static int64_t interface_key1413(const uint16_t *path,unsigned create,unsigned access,
                                w8_registry_result143 *result){
 w8_registry_request143 request={.root=0x80000001u,.name=(uintptr_t)path,.access=access};
 return interface_registry1413(create?2:1,&request,result);
}

static int32_t interface_registry_status1413(int64_t status){
 switch(status){
 case 0:return 0;
 case -2:return if_missing1413;
 case -5:return (int32_t)0xc0000022u;
 case -8:case -1450:return if_full1413;
 default:return (int32_t)0xc0000185u;
 }
}

static unsigned interface_digest1413(w8_usb_interface1413 *identity,const void *suffix,
                                      unsigned suffix_bytes,uint8_t digest[32]){
 /* Serial-backed identities survive a port move. Devices without a readable
    serial are scoped to the enumerated controller and port path. */
 if(identity->serial_units)identity->controller_bdf=identity->port=identity->route=0;
 uint64_t install=sys8(W8_SYS_INFO,W8_INFO_INSTALL_GENERATION1412,0,0,0,0);
 engine_sha256_context hash;
 engine_sha256_init(&hash);
 return install&&engine_sha256_update(&hash,job8->product_root,len8(job8->product_root)+1)&&
    engine_sha256_update(&hash,&install,sizeof(install))&&
    engine_sha256_update(&hash,identity,sizeof(*identity))&&
    (!suffix_bytes||engine_sha256_update(&hash,suffix,suffix_bytes))&&engine_sha256_final(&hash,digest);
}

static int32_t MS driver_register_interface1413(wdm1413_device_object *pdo,const uint8_t *class_id,
 const wdm1413_unicode_string *reference,wdm1413_unicode_string *name){
 if(!interface_access1413(name,sizeof(*name),2)||!interface_access1413(class_id,16,1))
  return if_invalid1413;
 memset(name,0,sizeof(*name));
 if(reference&&(!interface_access1413(reference,sizeof(*reference),1)||reference->length))
  return if_invalid1413;
 lock_enter142(&driver_interfaces_lock1413);
 w8_usb_interface1413 identity;
 int32_t status=if_invalid1413;
 if(!pdo||pdo!=driver_usb_pdo1413||driver_device_closing1413||!interface_identity1413(&identity))goto done;
 uint8_t digest[32];
 if(!interface_digest1413(&identity,class_id,16,digest))goto done;
 uint16_t link[IF1413_LINK_UNITS]={0};
 memcpy(link,interface_link_prefix1413,sizeof(interface_link_prefix1413)-2);
 interface_hex1413(link+sizeof(interface_link_prefix1413)/2-1,digest,sizeof(digest));
 if(!driver_interfaces1413){
  driver_interfaces1413=calloc8(IF1413_SLOTS,sizeof(*driver_interfaces1413));
  if(!driver_interfaces1413){status=if_full1413;goto done;}
 }
 interface_registration1413 *slot=0;
 for(unsigned i=0;i<IF1413_SLOTS;++i){
  interface_registration1413 *item=&driver_interfaces1413[i];
  if(!memcmp(item->link,link,sizeof(link))){slot=item;break;}
  if(!slot&&!item->link[0])slot=item;
 }
 if(!slot){status=if_full1413;goto done;}
 uint16_t *copy=driver_pool_allocate1413(0x40,sizeof(link),IF1413_STRING_TAG);
 if(!copy){status=if_full1413;goto done;}
 if(!slot->link[0]){
  uint16_t path[IF1413_KEY_UNITS]={0};
  memcpy(path,interface_path_prefix1413,sizeof(interface_path_prefix1413)-2);
  interface_hex1413(path+sizeof(interface_path_prefix1413)/2-1,digest,sizeof(digest));
  w8_registry_result143 result={0};
  int64_t error=interface_key1413(path,1,3,&result);
  if(!error){
   w8_registry_request143 close={.root=result.handle};
   error=interface_registry1413(5,&close,0);
  }
  if(error){
   driver_pool_free1413(copy,IF1413_STRING_TAG);
   status=interface_registry_status1413(error);
   goto done;
  }
  memcpy(slot->link,link,sizeof(link));
  memcpy(slot->class_id,class_id,sizeof(slot->class_id));
  memcpy(slot->path,path,sizeof(path));
  status=result.disposition==2?0x40000000:0;
 }else status=0x40000000;
 memcpy(copy,link,sizeof(link));
 unsigned units=0;
 while(link[units])++units;
 *name=(wdm1413_unicode_string){.length=(uint16_t)(units*2),.maximum_length=(uint16_t)sizeof(link),
                              .buffer=(uintptr_t)copy};
done:
 lock_leave142(&driver_interfaces_lock1413);
 return status;
}

static void MS driver_string_free1413(wdm1413_unicode_string *name){
 if(!interface_access1413(name,sizeof(*name),3))fail8("Invalid private WDM Unicode buffer.");
 if(name->buffer)driver_pool_free1413((void *)(uintptr_t)name->buffer,IF1413_STRING_TAG);
 memset(name,0,sizeof(*name));
}

static interface_registration1413 *interface_link1413(const wdm1413_unicode_string *name){
 if(!interface_access1413(name,sizeof(*name),1)||!name->length||
    (name->length&1)||name->length>=2*IF1413_LINK_UNITS||name->length>name->maximum_length||
    !interface_access1413((void *)(uintptr_t)name->buffer,name->length,1))return 0;
 if(!driver_interfaces1413)return 0;
 for(unsigned i=0;i<IF1413_SLOTS;++i){
  interface_registration1413 *item=&driver_interfaces1413[i];
  if(!item->link[0])continue;
  unsigned units=0;
  while(item->link[units])++units;
  if(name->length==2*units&&!memcmp(item->link,(const void *)(uintptr_t)name->buffer,name->length))return item;
 }
 return 0;
}

static int32_t MS driver_open_interface_registry1413(const wdm1413_unicode_string *name,
 unsigned access,uint64_t *result_handle){
 if(!interface_access1413(result_handle,sizeof(*result_handle),2))return if_invalid1413;
 *result_handle=0;
 if(driver_execution_level1413())return if_invalid1413;
 if(access&0x80000000u)access=(access&~0x80000000u)|0x20019u;
 if(access&0x40000000u)access=(access&~0x40000000u)|0x20006u;
 if(!access||(access&~0x2001fu))return (int32_t)0xc0000022u;
 access=(access&0x1fu)?access&0x2001fu:0x20019u;
 lock_enter142(&driver_interfaces_lock1413);
 interface_registration1413 *item=interface_link1413(name);
 int32_t status=if_missing1413;
 if(item){
  w8_registry_result143 opened={0};
  status=interface_registry_status1413(interface_key1413(item->path,0,access,&opened));
  if(!status)*result_handle=opened.handle;
 }
 lock_leave142(&driver_interfaces_lock1413);
 return status;
}

static int32_t MS driver_set_interface_state1413(const wdm1413_unicode_string *name,uint8_t enable){
 if(enable>1||driver_execution_level1413())return if_invalid1413;
 lock_enter142(&driver_interfaces_lock1413);
 interface_registration1413 *item=interface_link1413(name);
 int32_t status=if_missing1413;
 if(item){
  w8_usb_interface1413 identity;
  if(enable&&!interface_identity1413(&identity))status=if_removed1413;
  else if(item->enabled==enable)status=enable?0x40000000:if_missing1413;
  else{item->enabled=enable;status=0;}
 }
 lock_leave142(&driver_interfaces_lock1413);
 return status;
}

static int32_t MS driver_get_interfaces1413(const uint8_t *class_id,const wdm1413_device_object *pdo,
                                            uint32_t flags,uint16_t **names){
 if(driver_execution_level1413()||flags>1||!interface_access1413(class_id,16,1)||
    !interface_access1413(names,sizeof(*names),2)||(pdo&&pdo!=driver_usb_pdo1413))
  return if_invalid1413;
 lock_enter142(&driver_interfaces_lock1413);
 w8_usb_interface1413 identity;
 uint16_t list[IF1413_SLOTS*IF1413_LINK_UNITS+1];
 unsigned used=0;
 if(driver_interfaces1413&&interface_identity1413(&identity)){
  for(unsigned i=0;i<IF1413_SLOTS;++i){
   const interface_registration1413 *item=&driver_interfaces1413[i];
   if(!item->link[0]||(!item->enabled&&!flags)||memcmp(item->class_id,class_id,16))continue;
   unsigned units=0;
   while(item->link[units])++units;
   memcpy(list+used,item->link,(units+1)*sizeof(*list));
   used+=units+1;
  }
 }
 list[used++]=0;
 uint16_t *copy=driver_pool_allocate1413(0x40,used*sizeof(*copy),IF1413_STRING_TAG);
 if(copy){
  memcpy(copy,list,used*sizeof(*copy));
  memcpy(names,&copy,sizeof(copy));
 }
 lock_leave142(&driver_interfaces_lock1413);
 return copy?0:if_full1413;
}

static int32_t interface_durable1413(const uint16_t *path,unsigned create,const wdm1413_property_key *key,
 uint32_t locale,unsigned operation,interface_value1413 *value){
 uint8_t identity[sizeof(*key)+sizeof(locale)];
 uint16_t name[2*sizeof(identity)+1];
 memcpy(identity,key,sizeof(*key));
 memcpy(identity+sizeof(*key),&locale,sizeof(locale));
 interface_hex1413(name,identity,sizeof(identity));
 w8_registry_result143 result={0};
 int64_t status=interface_key1413(path,create,operation==4?1:2,&result);
 if(status)return interface_registry_status1413(status);
 w8_registry_request143 request={.root=result.handle,.name=(uintptr_t)name,
   .type=3,.data=(uintptr_t)value,.bytes=sizeof(*value)};
 status=interface_registry1413(operation,&request,&result);
 w8_registry_request143 close={.root=request.root};
 int64_t close_status=interface_registry1413(5,&close,0);
 if(!status&&operation==4&&(result.type!=3||result.bytes!=sizeof(*value)||value->size>IF1413_DATA))
  return (int32_t)0xc000003eu;
 return interface_registry_status1413(status?status:close_status);
}

static unsigned interface_value_valid1413(uint32_t type,uint32_t size,const void *data){
 if(type==0x1003u)return size!=0; /* DEVPROP_TYPE_BINARY */
 if(type==7)return size==4; /* DEVPROP_TYPE_UINT32 */
 if(type==0x0d)return size==16; /* DEVPROP_TYPE_GUID */
 if(type!=0x12u||size<2||(size&1))return 0;
 uint16_t end;
 memcpy(&end,(const uint8_t *)data+size-2,sizeof(end));
 return !end; /* DEVPROP_TYPE_STRING */
}

static int32_t MS driver_set_interface_property1413(const wdm1413_unicode_string *name,
 const wdm1413_property_key *key,uint32_t locale,uint32_t flags,uint32_t type,uint32_t size,const void *data){
 if(!interface_access1413(key,sizeof(*key),1)||locale==0x400||locale==0x800||flags>1||
    size>IF1413_DATA||(!data&&size)||
    (data&&(!interface_access1413(data,size,1)||!interface_value_valid1413(type,size,data))))
  return if_invalid1413;
 lock_enter142(&driver_interfaces_lock1413);
 interface_registration1413 *item=interface_link1413(name);
 w8_usb_interface1413 identity;
 int32_t status=if_missing1413;
 if(!item)goto done;
 if(!interface_identity1413(&identity)){status=if_removed1413;goto done;}
 interface_property1413 *slot=0,*vacancy=0;
 for(unsigned i=0;i<8;++i){
  interface_property1413 *property=&item->properties[i];
  if(property->live&&property->locale==locale&&!memcmp(&property->key,key,sizeof(*key))){slot=property;break;}
  if(!property->live&&!vacancy)vacancy=property;
 }
 if(flags){
  interface_value1413 value={.type=type,.size=size};
  if(data)memcpy(value.bytes,data,size);
  status=interface_durable1413(item->path,0,key,locale,data?3:6,&value);
  if(!status&&slot)slot->live=0;
 }else if(!data){
  if(slot){slot->live=0;status=0;}
 }else{
  if(!slot)slot=vacancy;
  if(!slot){status=if_full1413;goto done;}
  slot->key=*key;slot->locale=locale;slot->live=1;
  slot->value.type=type;slot->value.size=size;
  memcpy(slot->value.bytes,data,size);
  status=0;
 }
done:
 lock_leave142(&driver_interfaces_lock1413);
 return status;
}

static int32_t MS driver_get_interface_property1413(const wdm1413_unicode_string *name,
 const wdm1413_property_key *key,uint32_t locale,uint32_t flags,uint32_t size,void *data,
 uint32_t *required,uint32_t *type){
 if(!interface_access1413(key,sizeof(*key),1)||!interface_access1413(required,sizeof(*required),2)||
    !interface_access1413(type,sizeof(*type),2)||locale==0x400||locale==0x800||flags||
    (size&&!data))return if_invalid1413;
 lock_enter142(&driver_interfaces_lock1413);
 interface_registration1413 *item=interface_link1413(name);
 w8_usb_interface1413 identity;
 int32_t status=if_missing1413;
 if(!item)goto done;
 if(!interface_identity1413(&identity)){status=if_removed1413;goto done;}
 interface_value1413 loaded;
 const interface_value1413 *value=0;
 for(unsigned i=0;i<8;++i){
  interface_property1413 *slot=&item->properties[i];
  if(slot->live&&slot->locale==locale&&!memcmp(&slot->key,key,sizeof(*key))){value=&slot->value;break;}
 }
 if(!value){
  status=interface_durable1413(item->path,0,key,locale,4,&loaded);
  if(status)goto done;
  value=&loaded;
 }
 *required=value->size;
 if(size<value->size){status=if_small1413;goto done;}
 if(!interface_access1413(data,value->size,2)){status=if_invalid1413;goto done;}
 memcpy(data,value->bytes,value->size);
 *type=value->type;
 status=0;
done:
 lock_leave142(&driver_interfaces_lock1413);
 return status;
}


static const uint16_t device_property_prefix1413[]=u"Software\\Engacer\\DeviceProperties\\";
enum { DEVICE_PROPERTY_PATH_UNITS1413=sizeof(device_property_prefix1413)/2+64 };

static unsigned device_hardware_ids_key1413(const wdm1413_property_key *key){
 static const uint8_t format[16]={0x4e,0x25,0x5c,0xa4,0x1c,0xdf,0xfd,0x4e,
                                0x80,0x20,0x67,0xd1,0x46,0xa8,0x50,0xe0};
 return key->property_id==3&&!memcmp(key->format_id,format,sizeof(format));
}

static int32_t device_property_path1413(const wdm1413_device_object *pdo,uint16_t *path){
 lock_enter142(&driver_device_lock1413);
 unsigned owned=pdo&&pdo==driver_usb_pdo1413&&!driver_device_closing1413;
 w8_usb_interface1413 identity;
 unsigned live=owned&&interface_identity1413(&identity);
 lock_leave142(&driver_device_lock1413);
 if(!owned)return if_invalid1413;
 if(!live)return if_removed1413;
 uint8_t digest[32];
 if(!interface_digest1413(&identity,0,0,digest))return if_invalid1413;
 memcpy(path,device_property_prefix1413,sizeof(device_property_prefix1413)-2);
 interface_hex1413(path+sizeof(device_property_prefix1413)/2-1,digest,sizeof(digest));
 return 0;
}

static int32_t MS driver_set_device_property1413(wdm1413_device_object *pdo,
 const wdm1413_property_key *key,uint32_t locale,uint32_t flags,uint32_t type,uint32_t size,const void *data){
 if(driver_execution_level1413()||!interface_access1413(key,sizeof(*key),1)||
    locale==0x400||locale==0x800||flags>1||size>IF1413_DATA||(!data&&(size||type))||
    (data&&(!interface_access1413(data,size,1)||!interface_value_valid1413(type,size,data))))
  return if_invalid1413;
 if(device_hardware_ids_key1413(key))return (int32_t)0xc0000022u;
 uint16_t path[DEVICE_PROPERTY_PATH_UNITS1413];
 int32_t status=device_property_path1413(pdo,path);
 if(status)return status;
 interface_value1413 value={.type=type,.size=size};
 if(data)memcpy(value.bytes,data,size);
 /* Windows 8 and later persist both accepted flag values. */
 return interface_durable1413(path,data!=0,key,locale,data?3:6,&value);
}

static int32_t MS driver_get_device_property1413(wdm1413_device_object *pdo,
 const wdm1413_property_key *key,uint32_t locale,uint32_t flags,uint32_t size,
 void *data,uint32_t *required,uint32_t *type){
 if(!interface_access1413(key,sizeof(*key),1)||!interface_access1413(required,sizeof(*required),2)||
    !interface_access1413(type,sizeof(*type),2)||locale==0x400||locale==0x800||flags||
    (size&&!data))return if_invalid1413;
 if(device_hardware_ids_key1413(key)){
  int32_t status=driver_usb_hardware_ids1413(pdo,size,data,required);
  if(!status)*type=0x2012u; /* DEVPROP_TYPE_STRING_LIST */
  return status==(int32_t)0xc0000010u?if_invalid1413:status;
 }
 if(driver_execution_level1413())return if_invalid1413;
 uint16_t path[DEVICE_PROPERTY_PATH_UNITS1413];
 int32_t status=device_property_path1413(pdo,path);
 if(status)return status;
 interface_value1413 value;
 status=interface_durable1413(path,0,key,locale,4,&value);
 if(status)return status;
 *required=value.size;
 if(size<value.size)return if_small1413;
 if(!interface_access1413(data,value.size,2))return if_invalid1413;
 memcpy(data,value.bytes,value.size);
 *type=value.type;
 return 0;
}
