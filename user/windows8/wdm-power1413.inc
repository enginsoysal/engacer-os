/* Private WDM notifications backed by the native console scanout state. */
typedef int32_t (MS *power_callback1413)(const uint8_t *,void *,uint32_t,void *);
typedef struct {
 uint8_t setting[16];
 power_callback1413 callback;
 void *context;
 uint64_t handle,delivering;
 unsigned value,removed;
} power_registration1413;

static lock142 power_lock1413;
static power_registration1413 power_callbacks1413[8];
static uint64_t power_generation1413;
static HANDLE power_worker1413;
static unsigned power_stopping1413;

static int64_t power_display_state1413(void){
 return (int64_t)sys8(W8_SYS_INFO,W8_INFO_CONSOLE_SCANOUT1413,0,0,0,0);
}

static void power_deliver1413(power_registration1413 *registration,unsigned value){
 uint8_t setting[16];
 memcpy(setting,registration->setting,sizeof(setting));
 power_callback1413 callback=registration->callback;
 void *context=registration->context;
 registration->value=value;
 registration->delivering=tid142();
 lock_leave142(&power_lock1413);
 callback(setting,&value,sizeof(value),context);
 lock_enter142(&power_lock1413);
 registration->delivering=0;
}

static unsigned MS power_worker_run1413(void *unused){
 (void)unused;
 for(;;){
  lock_enter142(&power_lock1413);
  if(power_stopping1413){lock_leave142(&power_lock1413);return 0;}
  int64_t state=power_display_state1413();
  if(state>=0)for(unsigned i=0;i<sizeof(power_callbacks1413)/sizeof(*power_callbacks1413);++i){
   power_registration1413 *item=power_callbacks1413+i;
   if(power_stopping1413)break;
   if(item->handle&&!item->removed&&!item->delivering&&item->value!=(unsigned)state)
    power_deliver1413(item,(unsigned)state);
  }
  lock_leave142(&power_lock1413);
  sys8(W8_SYS_SLEEP,20,0,0,0,0);
 }
}

static int32_t MS power_register1413(void *device,const uint8_t *setting,power_callback1413 callback,
                                       void *context,uint64_t *handle){
 static const uint8_t console[16]={0x56,0x95,0xe6,0x6f,0x4a,0x70,0xa0,0x47,0x8f,0x24,0xc2,0x8d,0x93,0x6f,0xda,0x47};
 static const uint8_t monitor[16]={0x15,0x10,0x73,0x02,0x10,0x45,0x26,0x45,0x99,0xe6,0xe5,0xa1,0x7e,0xbd,0x1a,0xea};
 const int32_t invalid=(int32_t)0xc000000du,full=(int32_t)0xc000009au;
 if(driver_execution_level1413()||!interface_access1413(handle,sizeof(*handle),2))return invalid;
 *handle=0;
 if((device&&device!=driver_device1413&&device!=driver_usb_pdo1413)||
    !interface_access1413(setting,16,1)||!feature_module1413||
    !driver_callback1413(feature_module1413,(uintptr_t)callback))return invalid;
 if(memcmp(setting,console,16)&&memcmp(setting,monitor,16))return (int32_t)0xc00000bbu;
 lock_enter142(&power_lock1413);
 int64_t state=power_display_state1413();
 if(state<0||power_stopping1413){lock_leave142(&power_lock1413);return (int32_t)0xc00000bbu;}
 unsigned index=0;
 while(index<sizeof(power_callbacks1413)/sizeof(*power_callbacks1413)&&power_callbacks1413[index].handle)++index;
 if(index==sizeof(power_callbacks1413)/sizeof(*power_callbacks1413)||power_generation1413==UINT32_MAX){
  lock_leave142(&power_lock1413);return full;
 }
 if(!power_worker1413)power_worker1413=driver_worker_start1413(power_worker_run1413,0);
 if(!power_worker1413){lock_leave142(&power_lock1413);return full;}
 power_registration1413 *item=power_callbacks1413+index;
 *item=(power_registration1413){.callback=callback,.context=context,
                               .handle=UINT64_C(0x504f000000000000)|++power_generation1413};
 memcpy(item->setting,setting,sizeof(item->setting));
 *handle=item->handle;
 power_deliver1413(item,(unsigned)state);
 lock_leave142(&power_lock1413);
 return 0;
}

static int32_t MS power_unregister1413(uint64_t handle){
 if(!handle||driver_execution_level1413())return (int32_t)0xc000000du;
 lock_enter142(&power_lock1413);
 for(unsigned i=0;i<sizeof(power_callbacks1413)/sizeof(*power_callbacks1413);++i){
  power_registration1413 *item=power_callbacks1413+i;
  if(item->handle!=handle||item->removed)continue;
  if(item->delivering==tid142()){lock_leave142(&power_lock1413);return (int32_t)0xc000000du;}
  item->removed=1;
  while(item->delivering){
   lock_leave142(&power_lock1413);
   sys8(W8_SYS_SLEEP,1,0,0,0,0);
   lock_enter142(&power_lock1413);
  }
  memset(item,0,sizeof(*item));
  lock_leave142(&power_lock1413);
  return 0;
 }
 lock_leave142(&power_lock1413);
 return (int32_t)0xc000000du;
}

static void power_stop1413(void){
 lock_enter142(&power_lock1413);
 power_stopping1413=1;
 HANDLE worker=power_worker1413;
 lock_leave142(&power_lock1413);
 if(worker){
  driver_worker_join1413(worker);
  power_worker1413=0;
 }
}
