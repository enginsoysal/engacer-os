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
 unsigned slot=0;
 while(slot<8&&wdm_registry_handles1413[slot])++slot;
 int32_t status=(int32_t)0xc000009au;
 if(parent&&wdm_registry_slot1413(parent)==8)status=(int32_t)0xc0000008u;
 else if(slot<8){
  w8_registry_request143 request={.root=parent?parent:0x80000001u,.name=(uintptr_t)path,.access=access};
  w8_registry_result143 opened={0};
  status=wdf_registry_status1413(driver_config_registry1413(1,&request,&opened));
  if(!status)*result=wdm_registry_handles1413[slot]=opened.handle;
 }
 lock_leave142(&wdm_registry_lock1413);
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
