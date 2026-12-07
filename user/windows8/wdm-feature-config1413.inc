/* Per-process WDM feature configuration backed by the owning app's HKCU.
 * The driver observes a consistent snapshot at each passive dispatch boundary. */
typedef struct {
 uint32_t id,flags,payload;
} driver_feature_config1413;
_Static_assert(sizeof(driver_feature_config1413)==12,"Feature configuration ABI");

typedef struct {
 unsigned count;
 driver_feature_config1413 records[32];
} driver_feature_store1413;

static lock142 driver_config_lock1413;
static uint64_t driver_config_stamp1413;
static driver_feature_store1413 driver_config_stores1413[2];
static int32_t driver_config_error1413;

static int64_t driver_config_registry1413(unsigned operation,w8_registry_request143 *request,
                                         w8_registry_result143 *result){
 request->result=(uintptr_t)result;
 return (int64_t)sys8(W8_SYS_REGISTRY143,operation,(uintptr_t)request,0,0,0);
}

static int driver_config_read1413(driver_feature_store1413 stores[2]){
 static const uint16_t key[]=u"Software\\Engacer\\DriverFeatures";
 const uint16_t *names[]={u"Boot",u"Runtime"};
 w8_registry_request143 request={.root=0x80000001u,.name=(uintptr_t)key,.access=1};
 w8_registry_result143 result={0};
 int64_t status=driver_config_registry1413(1,&request,&result);
 if(status==-2)return 1;
 if(status)return 0;
 uint64_t handle=result.handle;
 unsigned valid=1;
 for(unsigned i=0;i<2&&valid;++i){
  request=(w8_registry_request143){.root=handle,.name=(uintptr_t)names[i],
                                  .data=(uintptr_t)stores[i].records,.bytes=sizeof(stores[i].records)};
  status=driver_config_registry1413(4,&request,&result);
  if(status==-2)continue;
  if(status||result.type!=3||result.bytes>sizeof(stores[i].records)||
     result.bytes%sizeof(driver_feature_config1413)){valid=0;break;}
  stores[i].count=result.bytes/sizeof(driver_feature_config1413);
  for(unsigned j=0;j<stores[i].count;++j){
   const driver_feature_config1413 *entry=stores[i].records+j;
   if(!entry->id||(j&&entry->id<=stores[i].records[j-1].id)||
      entry->flags&0xffff0000u||((entry->flags>>4)&3)==3||((entry->flags>>14)&3)==3){
    valid=0;
    break;
   }
  }
 }
 request=(w8_registry_request143){.root=handle};
 status=driver_config_registry1413(5,&request,0);
 return valid&&!status;
}

static void driver_config_refresh1413(void){
 driver_feature_store1413 next[2]={0};
 lock_enter142(&driver_config_lock1413);
 if(!driver_config_read1413(next))
  driver_config_error1413=(int32_t)0xc000003eu;
 else if(!driver_config_stamp1413||memcmp(next,driver_config_stores1413,sizeof(next))){
  if(driver_config_stamp1413==UINT64_MAX)
   driver_config_error1413=(int32_t)0xc000009au;
  else{
   memcpy(driver_config_stores1413,next,sizeof(next));
   ++driver_config_stamp1413;
   driver_config_error1413=0;
  }
 }else driver_config_error1413=0;
 lock_leave142(&driver_config_lock1413);
}

static uint64_t MS driver_config_stamp_query1413(void){
 lock_enter142(&driver_config_lock1413);
 uint64_t stamp=driver_config_stamp1413;
 lock_leave142(&driver_config_lock1413);
 return stamp;
}

static int32_t MS driver_config_query1413(uint32_t id,unsigned type,uint64_t *stamp,
                                         driver_feature_config1413 *configuration){
 if(type>=2||!interface_access1413(stamp,sizeof(*stamp),2)||
    !interface_access1413(configuration,sizeof(*configuration),2))
  return (int32_t)0xc000000du;
 lock_enter142(&driver_config_lock1413);
 int32_t status=driver_config_error1413;
 if(!status){
  *stamp=driver_config_stamp1413;
  const driver_feature_store1413 *store=driver_config_stores1413+type;
  status=(int32_t)0xc0000225u;
  for(unsigned i=0;i<store->count&&store->records[i].id<=id;++i){
   if(store->records[i].id!=id)continue;
   *configuration=store->records[i];
   status=0;
  }
 }
 lock_leave142(&driver_config_lock1413);
 return status;
}
