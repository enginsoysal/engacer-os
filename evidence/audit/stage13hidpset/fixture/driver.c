#include <engine/windows/wdm1413.h>
__declspec(dllimport) wdm1413_device_object *IoGetLowerDeviceObject(wdm1413_device_object *);
__declspec(dllimport) intptr_t ObfDereferenceObject(const void *);
__declspec(dllimport) int32_t IoGetDevicePropertyData(wdm1413_device_object *,const wdm1413_property_key *,uint32_t,uint32_t,uint32_t,void *,uint32_t *,uint32_t *);
__declspec(dllimport) int32_t IoSetDevicePropertyData(wdm1413_device_object *,const wdm1413_property_key *,uint32_t,uint32_t,uint32_t,uint32_t,const void *);
__declspec(dllimport) void IofCompleteRequest(wdm1413_irp *,uint8_t);
static int32_t dispatch(wdm1413_device_object *device,wdm1413_irp *request){
 static const wdm1413_property_key key={{0x3e,0x68,0x25,0x4b,0x1b,0x22,0x4e,0x1c,0xa0,0x62,0x51,0xc0,0x39,0x2d,0x2a,0x45},71};
 static const wdm1413_property_key hardware={{0x4e,0x25,0x5c,0xa4,0x1c,0xdf,0xfd,0x4e,0x80,0x20,0x67,0xd1,0x46,0xa8,0x50,0xe0},3};
 const int32_t missing=(int32_t)0xc0000034u,invalid=(int32_t)0xc000000du;
 uint32_t *buffer=(void *)(uintptr_t)request->system_buffer;
 wdm1413_device_object *pdo=IoGetLowerDeviceObject(device);
 int32_t status=(int32_t)0xc000003eu;
 if(pdo){
  uint32_t required=0,type=0,value=0,rejected=0;
  unsigned phase=buffer[0];
  const uint32_t expected=buffer[1];
  uint32_t supplied=expected;
  unsigned ok=1;
  if(phase==1){
   ok&=IoGetDevicePropertyData(pdo,&key,0,0,0,0,&required,&type)==missing;
   ok&=IoSetDevicePropertyData(device,&key,0,0,7,4,&supplied)==invalid;
   ok&=IoSetDevicePropertyData(pdo,&hardware,0,0,7,4,&supplied)==(int32_t)0xc0000022u;
   ok&=IoSetDevicePropertyData(pdo,&key,0,0,7,4,&supplied)==0;
   supplied=~supplied;
  }
  ok&=IoGetDevicePropertyData(pdo,&key,0,0,0,0,&required,&type)==(int32_t)0xc0000023u&&required==4;
  ok&=IoGetDevicePropertyData(pdo,&key,0,0,4,&value,&required,&type)==0&&type==7&&value==expected;
  ok&=IoGetDevicePropertyData(pdo,&key,0x409,0,4,&rejected,&required,&type)==missing;
  if(phase==2){
   ok&=IoSetDevicePropertyData(pdo,&key,0,1,0,0,0)==0;
   ok&=IoGetDevicePropertyData(pdo,&key,0,0,4,&rejected,&required,&type)==missing;
  }
  ObfDereferenceObject(pdo);
  if(ok&&(phase==1||phase==2)){
   status=0;
   buffer[0]=value;
   request->io_status.information=4;
  }
 }
 request->io_status.result.status=status;
 IofCompleteRequest(request,0);
 return status;
}
int32_t DriverEntry(wdm1413_driver_object *driver,const void *path){
 (void)path;
 driver->major_function[14]=(uintptr_t)dispatch;
 return 0;
}
