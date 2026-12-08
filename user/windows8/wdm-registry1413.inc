/* NT registry paths get an app-local machine view backed by the same kernel registry. */
typedef struct {
 uint32_t length;
 uint64_t root;
 const wdm1413_unicode_string *name;
 uint32_t attributes;
 uintptr_t security,quality;
} wdm1413_object_attributes;
_Static_assert(sizeof(wdm1413_object_attributes)==48,"AMD64 OBJECT_ATTRIBUTES");
static lock142 wdm_registry_lock1413;
static uint64_t wdm_registry_handles1413[8];

static unsigned wdm_registry_slot1413(uint64_t handle){
 if(handle)for(unsigned i=0;i<8;i++)if(wdm_registry_handles1413[i]==handle)return i;
 return 8;
}

/* The caller holds the WDM registry lock. */
static int32_t wdm_registry_capability1413(unsigned operation,uint64_t root,const WCHAR *path,
 unsigned access,uint64_t *result,unsigned *disposition){
 unsigned slot=8;
 for(unsigned i=0;i<8;i++)if(!wdm_registry_handles1413[i]){slot=i;break;}
 if(slot==8)return (int32_t)0xc000009au;
 w8_registry_request143 request={.root=root,.name=(uintptr_t)path,.access=access};
 w8_registry_result143 opened={0};
 int32_t status=wdf_registry_status1413(driver_config_registry1413(operation,&request,&opened));
 if(!status){
  *result=wdm_registry_handles1413[slot]=opened.handle;
  if(disposition)*disposition=opened.disposition;
 }
 return status;
}

static int32_t MS wdm_registry_open_device1413(wdm1413_device_object *device,
 unsigned type,unsigned access,uint64_t *result){
 if(driver_execution_level1413()||!interface_access1413(result,sizeof(*result),2))return wdf_invalid1413;
 *result=0;
 if(type!=1)return wdf_unsupported1413;
 if(access&0x80000000u)access=(access&~0x80000000u)|0x20019u;
 if(access&0x40000000u)access=(access&~0x40000000u)|0x20006u;
 if(!access||(access&~0x1f001fu))return (int32_t)0xc0000022u;
 access=(access&0x1fu)?access&0x2001fu:0x20019u;
 lock_enter142(&driver_device_lock1413);
 uint64_t session=device&&device==driver_usb_pdo1413&&!driver_device_closing1413?
                  driver_usb_session1413:0;
 lock_leave142(&driver_device_lock1413);
 if(!session)return (int32_t)0xc000009du;
 WCHAR path[600];
 int32_t status=driver_registry_device_path1413(session,path);
 if(status)return status;
 lock_enter142(&wdm_registry_lock1413);
 status=wdm_registry_capability1413(2,0x80000001u,path,access,result,0);
 lock_leave142(&wdm_registry_lock1413);
 return status;
}

static int32_t MS wdm_registry_open_interface1413(const wdm1413_unicode_string *name,
 unsigned access,uint64_t *result){
 if(driver_execution_level1413()||!interface_access1413(result,sizeof(*result),2))return wdf_invalid1413;
 *result=0;
 if(access&0x80000000u)access=(access&~0x80000000u)|0x20019u;
 if(access&0x40000000u)access=(access&~0x40000000u)|0x20006u;
 if(!access||(access&~0x2001fu))return (int32_t)0xc0000022u;
 access=(access&0x1fu)?access&0x2001fu:0x20019u;
 WCHAR path[IF1413_KEY_UNITS];
 lock_enter142(&driver_interfaces_lock1413);
 interface_registration1413 *item=interface_link1413(name);
 if(item)memcpy(path,item->path,sizeof(path));
 lock_leave142(&driver_interfaces_lock1413);
 if(!item)return (int32_t)0xc0000034u;
 lock_enter142(&wdm_registry_lock1413);
 int32_t status=wdm_registry_capability1413(1,0x80000001u,path,access,result,0);
 lock_leave142(&wdm_registry_lock1413);
 return status;
}

static int32_t MS wdm_registry_open1413(uint64_t *result,unsigned access,const wdm1413_object_attributes *attributes){
 if(driver_execution_level1413()||!interface_access1413(result,sizeof(*result),2))return wdf_invalid1413;
 *result=0;
 if(!interface_access1413(attributes,sizeof(*attributes),1)||attributes->length!=sizeof(*attributes)||
    attributes->security||attributes->quality||(attributes->attributes&~0x240u))return wdf_invalid1413;
 if(access&0x80000000u)access=(access&~0x80000000u)|0x20019u;
 if(access&0x40000000u)access=(access&~0x40000000u)|0x20006u;
 if(!access||(access&~0x2001fu))return (int32_t)0xc0000022u;
 WCHAR name[256],local[300];
 if(!wdf_registry_copy_name1413(attributes->name,name)||!name[0])return wdf_invalid1413;
 uint64_t parent=attributes->root;
 const WCHAR *path=name;
 if(!parent){
  static const WCHAR nt[]=u"\\Registry\\Machine\\";
  static const WCHAR prefix[]=u"Software\\Engacer\\NTRegistry\\Machine\\";
  unsigned units=sizeof(nt)/sizeof(*nt)-1;
  for(unsigned i=0;i<units;i++){
   WCHAR ch=name[i];
   WCHAR expected=nt[i];
   if(ch>='A'&&ch<='Z')ch+=32;
   if(expected>='A'&&expected<='Z')expected+=32;
   if(ch!=expected)return (int32_t)0xc0000034u;
  }
  if(!name[units])return wdf_invalid1413;
  memcpy(local,prefix,sizeof(prefix)-sizeof(*prefix));
  memcpy(local+sizeof(prefix)/sizeof(*prefix)-1,name+units,(wlen8(name+units)+1)*sizeof(*name));
  path=local;
 }else if(name[0]=='\\')return wdf_invalid1413;
 lock_enter142(&wdm_registry_lock1413);
 int32_t status=parent&&wdm_registry_slot1413(parent)==8?(int32_t)0xc0000008u:
                wdm_registry_capability1413(1,parent?parent:0x80000001u,path,access,result,0);
 lock_leave142(&wdm_registry_lock1413);
 return status;
}

static int32_t MS wdm_registry_create1413(uint64_t *result,unsigned access,
 const wdm1413_object_attributes *attributes,unsigned title,const wdm1413_unicode_string *class_name,
 unsigned options,unsigned *disposition){
 if(driver_execution_level1413()||!interface_access1413(result,sizeof(*result),2)||
    (disposition&&!interface_access1413(disposition,sizeof(*disposition),2)))return wdf_invalid1413;
 *result=0;
 if(disposition)*disposition=0;
 if(!interface_access1413(attributes,sizeof(*attributes),1)||attributes->length!=sizeof(*attributes)||
    title||class_name||options||attributes->security||attributes->quality||
    (attributes->attributes&~0x240u))return wdf_invalid1413;
 if(access&0x80000000u)access=(access&~0x80000000u)|0x20019u;
 if(access&0x40000000u)access=(access&~0x40000000u)|0x20006u;
 if(!access||(access&~0x2001fu))return (int32_t)0xc0000022u;
 access=(access&0x1fu)?access&0x2001fu:0x20019u;
 WCHAR name[256],local[300];
 if(!wdf_registry_copy_name1413(attributes->name,name)||!name[0])return wdf_invalid1413;
 uint64_t parent=attributes->root;
 const WCHAR *path=name;
 if(!parent){
  static const WCHAR nt[]=u"\\Registry\\Machine\\";
  static const WCHAR prefix[]=u"Software\\Engacer\\NTRegistry\\Machine\\";
  unsigned units=sizeof(nt)/sizeof(*nt)-1;
  for(unsigned i=0;i<units;i++){
   WCHAR ch=name[i],expected=nt[i];
   if(ch>='A'&&ch<='Z')ch+=32;
   if(expected>='A'&&expected<='Z')expected+=32;
   if(ch!=expected)return (int32_t)0xc0000034u;
  }
  if(!name[units])return wdf_invalid1413;
  memcpy(local,prefix,sizeof(prefix)-sizeof(*prefix));
  memcpy(local+sizeof(prefix)/sizeof(*prefix)-1,name+units,
         (wlen8(name+units)+1)*sizeof(*name));
  path=local;
 }else if(name[0]=='\\')return wdf_invalid1413;
 lock_enter142(&wdm_registry_lock1413);
 unsigned created=0;
 int32_t status=parent&&wdm_registry_slot1413(parent)==8?(int32_t)0xc0000008u:
  wdm_registry_capability1413(2,parent?parent:0x80000001u,path,access,result,&created);
 lock_leave142(&wdm_registry_lock1413);
 if(!status&&disposition)*disposition=created;
 return status;
}

static int32_t MS wdm_registry_query1413(uint64_t handle,const wdm1413_unicode_string *name,
                                        unsigned type,void *output,uint32_t bytes,uint32_t *required){
 if(driver_execution_level1413()||!interface_access1413(required,sizeof(*required),2)||
    (bytes&&!interface_access1413(output,bytes,2)))return wdf_invalid1413;
 *required=0;
 /* KeyValuePartialInformation and KeyValuePartialInformationAlign64. */
 if(type!=2&&type!=4)return (int32_t)0xc0000003u;
 if(type==4&&((uintptr_t)output&7u))return (int32_t)0x80000002u;
 WCHAR value[256];
 if(!wdf_registry_copy_name1413(name,value))return wdf_invalid1413;
 unsigned header=type==2?12:8;
 w8_registry_request143 request={.root=handle,.name=(uintptr_t)value,
  .data=bytes>=header?(uintptr_t)output+header:0,.bytes=bytes>=header?bytes-header:0};
 w8_registry_result143 result={0};
 lock_enter142(&wdm_registry_lock1413);
 int64_t error=wdm_registry_slot1413(handle)==8?-6:driver_config_registry1413(4,&request,&result);
 lock_leave142(&wdm_registry_lock1413);
 if(error&&error!=-234)return wdf_registry_status1413(error);
 *required=header+result.bytes;
 if(bytes<header)return (int32_t)0xc0000023u;
 uint32_t fields[]={0,result.type,result.bytes};
 memcpy(output,fields+(type==4),header);
 return error?(int32_t)0x80000005u:0;
}

static int32_t MS wdm_registry_set1413(uint64_t handle,const wdm1413_unicode_string *name,
                                      uint32_t title,uint32_t type,const void *data,uint32_t bytes){
 WCHAR value[256];
 if(driver_execution_level1413()||title||!wdf_registry_copy_name1413(name,value)||
    (bytes&&!interface_access1413(data,bytes,1)))return wdf_invalid1413;
 w8_registry_request143 request={.root=handle,.name=(uintptr_t)value,.data=(uintptr_t)data,.bytes=bytes,.type=type};
 lock_enter142(&wdm_registry_lock1413);
 int64_t error=wdm_registry_slot1413(handle)==8?-6:driver_config_registry1413(3,&request,0);
 lock_leave142(&wdm_registry_lock1413);
 return wdf_registry_status1413(error);
}

static int32_t MS wdm_registry_close1413(uint64_t handle){
 if(driver_execution_level1413())return wdf_invalid1413;
 lock_enter142(&wdm_registry_lock1413);
 unsigned slot=wdm_registry_slot1413(handle);
 w8_registry_request143 request={.root=handle};
 int64_t error=slot==8?-6:driver_config_registry1413(5,&request,0);
 if(!error)wdm_registry_handles1413[slot]=0;
 lock_leave142(&wdm_registry_lock1413);
 return wdf_registry_status1413(error);
}

static void wdm_registry_close_all1413(void){
 for(unsigned slot=0;slot<8;slot++)if(wdm_registry_handles1413[slot]){
  w8_registry_request143 request={.root=wdm_registry_handles1413[slot]};
  if(driver_config_registry1413(5,&request,0))fail8("Private WDM registry capability could not close.");
  wdm_registry_handles1413[slot]=0;
 }
}

typedef struct {
 uintptr_t routine;
 uint32_t flags;
 const WCHAR *name;
 void *context;
 uint32_t default_type;
 const void *default_data;
 uint32_t default_length;
} wdm_registry_table1413;
_Static_assert(sizeof(wdm_registry_table1413)==56,"AMD64 RTL_QUERY_REGISTRY_TABLE");

enum {
 RTL_REGISTRY_REQUIRED1413=4,RTL_REGISTRY_NOEXPAND1413=16,
 RTL_REGISTRY_DIRECT1413=32,RTL_REGISTRY_TYPECHECK1413=256
};

static unsigned wdm_registry_counted1413(const WCHAR *text,wdm1413_unicode_string *name){
 if(!text)return 0;
 for(unsigned i=0;i<256;i++){
  if(!interface_access1413(text+i,sizeof(*text),1))return 0;
  if(!text[i]){
   *name=(wdm1413_unicode_string){.length=i*2,.maximum_length=i*2+2,.buffer=(uintptr_t)text};
   return 1;
  }
 }
 return 0;
}

static int32_t wdm_registry_direct1413(void *context,unsigned type,const void *data,unsigned bytes){
 const int32_t small=(int32_t)0xc0000023u;
 if(type==1||type==2||type==7){
  wdm1413_unicode_string *string=context;
  if(bytes<2||(bytes&1)||((const WCHAR *)data)[bytes/2-1]||
     !interface_access1413(string,sizeof(*string),3))return wdf_invalid1413;
  void *buffer=(void *)(uintptr_t)string->buffer;
  if(buffer){
   if(bytes>string->maximum_length)return small;
   if(!interface_access1413(buffer,bytes,2))return wdf_invalid1413;
  }else{
   buffer=driver_pool_allocate1413(0x40,bytes,IF1413_STRING_TAG);
   if(!buffer)return (int32_t)0xc000009au;
   string->buffer=(uintptr_t)buffer;
   string->maximum_length=(uint16_t)bytes;
  }
  memcpy(buffer,data,bytes);
  string->length=(uint16_t)(bytes-2);
  return 0;
 }
 if(bytes>sizeof(uint32_t)){
  if(!interface_access1413(context,sizeof(int32_t),1))return wdf_invalid1413;
  int32_t limit=*(const int32_t *)context;
  unsigned capacity=limit<0?0u-(unsigned)limit:(unsigned)limit;
  unsigned header=limit<0?0:8;
  if(capacity<header||bytes>capacity-header)return small;
  if(!interface_access1413(context,bytes+header,2))return wdf_invalid1413;
  if(header){
   uint32_t fields[]={bytes,type};
   memcpy(context,fields,sizeof(fields));
  }
  context=(uint8_t *)context+header;
 }else if(!interface_access1413(context,bytes,2))return wdf_invalid1413;
 memcpy(context,data,bytes);
 return 0;
}

static int32_t MS wdm_registry_query_table1413(uint32_t relative,const void *path,
 const wdm_registry_table1413 *table,void *context,const void *environment){
 const int32_t missing=(int32_t)0xc0000034u,unsupported=(int32_t)0xc00000bbu;
 if(driver_execution_level1413()||!table)return wdf_invalid1413;
 uint64_t handle=0;
 unsigned owned=!(relative&0x40000000u);
 int32_t status=0;
 if(owned){
  if(relative&~0x80000000u)return unsupported;
  wdm1413_unicode_string name;
  if(!wdm_registry_counted1413(path,&name))return wdf_invalid1413;
  wdm1413_object_attributes attributes={.length=sizeof(attributes),.name=&name,.attributes=0x40};
  status=wdm_registry_open1413(&handle,1,&attributes);
  if(status&&(status!=missing||!(relative&0x80000000u)))return status;
 }else{
  if(relative!=0x40000000u||!path)return wdf_invalid1413;
  handle=(uintptr_t)path;
 }
 (void)context;
 (void)environment;
 status=wdf_invalid1413;
 for(unsigned i=0;i<64;i++){
  if(!interface_access1413(table+i,sizeof(*table),1))break;
  wdm_registry_table1413 entry=table[i];
  if(!entry.name&&!entry.routine){status=0;break;}
  if(entry.routine||!(entry.flags&RTL_REGISTRY_DIRECT1413)||
     !(entry.flags&RTL_REGISTRY_TYPECHECK1413)||
     (entry.flags&~(RTL_REGISTRY_REQUIRED1413|RTL_REGISTRY_NOEXPAND1413|
                    RTL_REGISTRY_DIRECT1413|RTL_REGISTRY_TYPECHECK1413))){
   status=unsupported;
   break;
  }
  wdm1413_unicode_string name;
  if(!wdm_registry_counted1413(entry.name,&name)){status=wdf_invalid1413;break;}
  uint32_t value[1027],required=0;
  status=handle?wdm_registry_query1413(handle,&name,2,value,sizeof(value),&required):missing;
  if(status==missing&&!(entry.flags&RTL_REGISTRY_REQUIRED1413)){
   unsigned type=entry.default_type&255u;
   if(!type)continue;
   if(type!=(entry.default_type>>24)){status=(int32_t)0xc0000024u;break;}
   if((type==2||type==7)&&!(entry.flags&RTL_REGISTRY_NOEXPAND1413)){status=unsupported;break;}
   if(!entry.default_length||entry.default_length>4096||
      !interface_access1413(entry.default_data,entry.default_length,1)){status=wdf_invalid1413;break;}
   status=wdm_registry_direct1413(entry.context,type,entry.default_data,entry.default_length);
  }else if(!status){
   unsigned type=value[1];
   if(type!=(entry.default_type>>24)){status=(int32_t)0xc0000024u;break;}
   if((type==2||type==7)&&!(entry.flags&RTL_REGISTRY_NOEXPAND1413)){status=unsupported;break;}
   status=wdm_registry_direct1413(entry.context,type,value+3,value[2]);
  }
  if(status)break;
  status=wdf_invalid1413;
 }
 if(owned&&handle){
  int32_t closed=wdm_registry_close1413(handle);
  if(!status)status=closed;
 }
 return status;
}
