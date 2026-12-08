#include <engine/windows/wdm1413.h>

typedef int32_t (*PowerCallback)(const uint8_t *,void *,uint32_t,void *);
__declspec(dllimport) int32_t PoRegisterPowerSettingCallback(void *,const uint8_t *,PowerCallback,void *,uint64_t *);
__declspec(dllimport) int32_t PoUnregisterPowerSettingCallback(uint64_t);
__declspec(dllimport) int32_t DbgPrintEx(unsigned,unsigned,const char *,...);
__declspec(dllimport) void KeInitializeEvent(void *,unsigned,uint8_t);
__declspec(dllimport) int32_t KeWaitForSingleObject(void *,unsigned,int8_t,uint8_t,const int64_t *);
__declspec(dllimport) void IofCompleteRequest(wdm1413_irp *,uint8_t);
static const uint8_t console[16]={0x56,0x95,0xe6,0x6f,0x4a,0x70,0xa0,0x47,0x8f,0x24,0xc2,0x8d,0x93,0x6f,0xda,0x47};
static const uint8_t monitor[16]={0x15,0x10,0x73,0x02,0x10,0x45,0x26,0x45,0x99,0xe6,0xe5,0xa1,0x7e,0xbd,0x1a,0xea};
static const uint8_t unsupported[16]={0x93,0x39,0x23,0xe1,0xa4,0xea,0x0f,0x47,0x9d,0xe7,0xa3,0x51,0xc1,0xb6,0xfb,0x71};
typedef struct {const uint8_t *id;unsigned count,sequence,error;} observer;
static observer desktop={.id=console},primary={.id=monitor};
static uint64_t event[3];

static int32_t notify(const uint8_t *id,void *data,uint32_t bytes,void *context){
 observer *watch=context;
 unsigned count=__atomic_load_n(&watch->count,__ATOMIC_RELAXED);
 unsigned value=bytes==4&&data?*(const uint32_t *)data:2;
 for(unsigned i=0;i<16;++i)if(id[i]!=watch->id[i])value=2;
 if(value>1)__atomic_store_n(&watch->error,1,__ATOMIC_RELEASE);
 watch->sequence=(watch->sequence<<1)|value;
 __atomic_store_n(&watch->count,count+1,__ATOMIC_RELEASE);
 return 0;
}
static void delay(void){
 int64_t duration=-200000;
 KeWaitForSingleObject(event,0,0,0,&duration);
}
static unsigned wait_for(unsigned count,unsigned monitor_count){
 for(unsigned n=0;n<500;++n){
  if(__atomic_load_n(&desktop.count,__ATOMIC_ACQUIRE)>=count&&
     __atomic_load_n(&primary.count,__ATOMIC_ACQUIRE)>=monitor_count)return 1;
  delay();
 }
 return 0;
}
static unsigned verify(void){
 uint64_t first=0,second=0,unknown=1;
 KeInitializeEvent(event,0,0);
 if(PoRegisterPowerSettingCallback(0,unsupported,notify,&desktop,&unknown)!=(int32_t)0xc00000bbu||unknown)return 1;
 if(PoRegisterPowerSettingCallback(0,console,notify,&desktop,&first)||!first)return 2;
 if(PoRegisterPowerSettingCallback(0,monitor,notify,&primary,&second)||!second||first==second)return 3;
 if(desktop.count!=1||primary.count!=1||desktop.sequence!=1||primary.sequence!=1)return 4;
 DbgPrintEx(0,0,"POWER_INITIAL_ON\n");
 if(!wait_for(2,2)||desktop.sequence!=2||primary.sequence!=2)return 5;
 if(PoUnregisterPowerSettingCallback(second)||!PoUnregisterPowerSettingCallback(second))return 6;
 DbgPrintEx(0,0,"POWER_MONITOR_UNREGISTERED\n");
 if(!wait_for(3,2)||desktop.sequence!=5)return 7;
 for(unsigned n=0;n<5;++n)delay();
 if(primary.count!=2||desktop.count!=3||desktop.error||primary.error)return 8;
 if(PoUnregisterPowerSettingCallback(first))return 9;
 return 0;
}
static int32_t dispatch(wdm1413_device_object *device,wdm1413_irp *request){
 (void)device;
 unsigned result=verify();
 DbgPrintEx(0,0,"POWER_VERIFY %u\n",result);
 if(!result){
  *(uint32_t *)(uintptr_t)request->system_buffer^=0x5aa5fe23u;
  request->io_status.information=4;
 }
 int32_t status=result?(int32_t)0xc000003eu:0;
 request->io_status.result.status=status;
 IofCompleteRequest(request,0);
 return status;
}
int32_t DriverEntry(wdm1413_driver_object *driver,const void *path){
 (void)path;
 driver->major_function[14]=(uintptr_t)dispatch;
 return 0;
}
