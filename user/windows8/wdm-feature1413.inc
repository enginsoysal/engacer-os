/* Invocation-local Windows feature-use providers and reporting. */
typedef void (MS *feature_flush1413)(uint32_t,uintptr_t,void *);
typedef struct {
 uintptr_t begin,end;
 void *context;
 uint32_t flags,reserved;
} feature_provider_data1413;
typedef struct {
 uint32_t feature;
 uint16_t kind,count;
} feature_usage1413;
typedef struct {
 uint32_t feature;
 uint16_t kind,options;
} feature_notification1413;
_Static_assert(sizeof(feature_notification1413)==8,"Feature notification ABI");
typedef struct {
 uint32_t feature;
 uint16_t kind;
 uint64_t count;
} feature_total1413;

static lock142 feature_lock1413;
static const module141 *feature_module1413;
static uint64_t feature_serial1413;
static struct {
 uint64_t handle;
 feature_flush1413 callback;
 void *context;
 unsigned pending,active,closing;
} feature_providers1413[8];
static feature_total1413 feature_totals1413[64];
static unsigned feature_total_count1413,feature_dropped1413;
static feature_notification1413 feature_notifications1413[64];
static unsigned feature_notification_count1413;

static int feature_slot1413(uint64_t handle){
 unsigned slot=(unsigned)(handle&7);
 return handle&&feature_providers1413[slot].handle==handle?(int)slot:-1;
}

static int32_t MS driver_feature_register1413(feature_flush1413 callback,
 const feature_provider_data1413 *data,uint64_t *handle){
 if(!interface_access1413(handle,sizeof(*handle),2))return (int32_t)0xc000000du;
 *handle=0;
 if(!feature_module1413||!driver_callback1413(feature_module1413,(uintptr_t)callback))
  return (int32_t)0xc000000du;
 feature_provider_data1413 description={0};
 if(data){
  if(!interface_access1413(data,sizeof(*data),1))return (int32_t)0xc000000du;
  description=*data;
  if(description.flags>1||description.end<description.begin||
     (description.end-description.begin)%sizeof(uintptr_t)||
     description.end-description.begin>4096||
     (description.end>description.begin&&
      !interface_access1413((const void *)description.begin,description.end-description.begin,1)))
   return (int32_t)0xc000000du;
 }
 lock_enter142(&feature_lock1413);
 for(unsigned i=0;i<8&&feature_serial1413<UINT64_MAX/8;++i){
  if(feature_providers1413[i].handle)continue;
  feature_providers1413[i].handle=++feature_serial1413*8+i;
  feature_providers1413[i].callback=callback;
  feature_providers1413[i].context=description.context;
  *handle=feature_providers1413[i].handle;
  lock_leave142(&feature_lock1413);
  return 0;
 }
 lock_leave142(&feature_lock1413);
 return (int32_t)0xc000009au;
}

static void MS driver_feature_arm1413(uint64_t handle,uint32_t flags){
 if(flags>1)fail8("Invalid private feature provider flush flags.");
 lock_enter142(&feature_lock1413);
 int slot=feature_slot1413(handle);
 if(slot>=0&&!feature_providers1413[slot].closing)feature_providers1413[slot].pending=1;
 else slot=-1;
 lock_leave142(&feature_lock1413);
 if(slot<0)fail8("Invalid private feature provider flush handle.");
}

static void driver_feature_deliver1413(unsigned index){
 feature_flush1413 callback=0;
 void *context=0;
 lock_enter142(&feature_lock1413);
 if(feature_providers1413[index].pending&&!feature_providers1413[index].active){
  feature_providers1413[index].pending=0;
  feature_providers1413[index].active=1;
  callback=feature_providers1413[index].callback;
  context=feature_providers1413[index].context;
 }
 lock_leave142(&feature_lock1413);
 if(callback){
  callback(1,0,context);
  lock_enter142(&feature_lock1413);
  feature_providers1413[index].active=0;
  lock_leave142(&feature_lock1413);
 }
}

static void MS driver_feature_unregister1413(uint64_t handle){
 lock_enter142(&feature_lock1413);
 int slot=feature_slot1413(handle);
 if(slot>=0&&!feature_providers1413[slot].active&&!feature_providers1413[slot].closing)
  feature_providers1413[slot].closing=1;
 else slot=-1;
 lock_leave142(&feature_lock1413);
 if(slot<0)fail8("Invalid private feature provider unregister.");
 driver_feature_deliver1413((unsigned)slot);
 lock_enter142(&feature_lock1413);
 memset(&feature_providers1413[slot],0,sizeof(feature_providers1413[slot]));
 lock_leave142(&feature_lock1413);
}

static void MS driver_feature_record1413(const feature_usage1413 *usage,size_t count){
 if(!count)return;
 if(count>256||!interface_access1413(usage,count*sizeof(*usage),1))
  fail8("Invalid private feature usage report.");
 lock_enter142(&feature_lock1413);
 for(size_t i=0;i<count;++i){
  feature_usage1413 entry=usage[i];
  unsigned index=0;
  while(index<feature_total_count1413&&(feature_totals1413[index].feature!=entry.feature||
        feature_totals1413[index].kind!=entry.kind))++index;
  if(index==feature_total_count1413){
   if(index==sizeof(feature_totals1413)/sizeof(*feature_totals1413)){
    if(feature_dropped1413<UINT32_MAX)++feature_dropped1413;
    continue;
   }
   feature_totals1413[index]=(feature_total1413){.feature=entry.feature,.kind=entry.kind};
   ++feature_total_count1413;
  }
  uint64_t previous=feature_totals1413[index].count;
  feature_totals1413[index].count=UINT64_MAX-previous<entry.count?UINT64_MAX:previous+entry.count;
 }
 lock_leave142(&feature_lock1413);
}

static int32_t MS driver_feature_notify1413(const feature_notification1413 *report){
 if(!interface_access1413(report,sizeof(*report),1))return (int32_t)0xc000000du;
 lock_enter142(&feature_lock1413);
 if(feature_notification_count1413==sizeof(feature_notifications1413)/sizeof(*feature_notifications1413)){
  lock_leave142(&feature_lock1413);
  return (int32_t)0xc000009au;
 }
 feature_notifications1413[feature_notification_count1413++]=*report;
 lock_leave142(&feature_lock1413);
 return 0;
}

static void driver_feature_flush1413(void){
 for(unsigned i=0;i<8;++i)driver_feature_deliver1413(i);
}

static void driver_feature_close1413(void){
 memset(feature_providers1413,0,sizeof(feature_providers1413));
 for(unsigned i=0;i<feature_total_count1413;++i){
  const feature_total1413 *value=&feature_totals1413[i];
  print8("WDM feature usage: ");number8(value->feature);print8("/");number8(value->kind);
  print8("=");number8(value->count);print8("\n");
 }
 if(feature_dropped1413){
  print8("WDM feature reports dropped: ");number8(feature_dropped1413);print8("\n");
 }
 for(unsigned i=0;i<feature_notification_count1413;++i){
  const feature_notification1413 *value=&feature_notifications1413[i];
  print8("WDM feature notification: ");number8(value->feature);print8("/");
  number8(value->kind);print8("/");number8(value->options);print8("\n");
 }
 feature_module1413=0;
 feature_total_count1413=feature_dropped1413=0;
 feature_notification_count1413=0;
}
