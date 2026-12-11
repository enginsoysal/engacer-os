#include <engine/windows/wdm1413.h>
__declspec(dllimport) wdm1413_device_object *IoGetLowerDeviceObject(wdm1413_device_object *);
__declspec(dllimport) intptr_t ObfDereferenceObject(const void *);
__declspec(dllimport) int32_t IoRegisterDeviceInterface(wdm1413_device_object *,const uint8_t *,const wdm1413_unicode_string *,wdm1413_unicode_string *);
__declspec(dllimport) int32_t IoSetDeviceInterfaceState(const wdm1413_unicode_string *,uint8_t);
__declspec(dllimport) int32_t IoGetDeviceInterfaces(const uint8_t *,const wdm1413_device_object *,uint32_t,uint16_t **);
__declspec(dllimport) void RtlFreeUnicodeString(wdm1413_unicode_string *);
__declspec(dllimport) void ExFreePoolWithTag(void *,uint32_t);
__declspec(dllimport) void IofCompleteRequest(wdm1413_irp *,uint8_t);
static unsigned expect_list(const uint8_t *id,const wdm1413_device_object *pdo,unsigned flags,
                            const wdm1413_unicode_string *expected){
 uint16_t *list=0;
 if(IoGetDeviceInterfaces(id,pdo,flags,&list)||!list)return 0;
 unsigned valid=!list[0];
 if(expected){
  const uint16_t *name=(const void *)(uintptr_t)expected->buffer;
  unsigned units=expected->length/2;
  valid=list[0]&&list[units]==0&&list[units+1]==0;
  for(unsigned i=0;i<units;i++)valid&=list[i]==name[i];
 }
 ExFreePoolWithTag(list,0);
 return valid;
}
static unsigned verify(wdm1413_device_object *device){
 static const uint8_t first[16]={0x44,0x90,0x21,0x76,0x96,0x2a,0xe3,0x4f,0x81,0xd1,0x55,0xfc,0x50,0x5d,0xc0,0x09};
 static const uint8_t second[16]={0x25,0x45,0xa9,0xc0,0xdf,0x01,0x72,0x43,0xbb,0x12,0x77,0x5b,0x8c,0x30,0x43,0xf2};
 wdm1413_device_object *pdo=IoGetLowerDeviceObject(device);
 if(!pdo)return 0;
 wdm1413_unicode_string one={0},two={0};
 unsigned valid=IoRegisterDeviceInterface(pdo,first,0,&one)>=0&&
  IoRegisterDeviceInterface(pdo,second,0,&two)>=0;
 if(valid){
  valid&=expect_list(first,pdo,0,0)&&expect_list(first,0,1,&one)&&
     IoSetDeviceInterfaceState(&one,0)==(int32_t)0xc0000034u;
  valid&=IoSetDeviceInterfaceState(&one,1)==0&&IoSetDeviceInterfaceState(&one,1)==0x40000000&&
     expect_list(first,pdo,0,&one)&&expect_list(second,0,0,0);
  valid&=IoSetDeviceInterfaceState(&one,0)==0&&expect_list(first,pdo,0,0)&&
     expect_list(first,pdo,1,&one)&&expect_list(second,pdo,1,&two);
 }
 if(one.buffer)RtlFreeUnicodeString(&one);
 if(two.buffer)RtlFreeUnicodeString(&two);
 ObfDereferenceObject(pdo);
 return valid;
}
static int32_t dispatch(wdm1413_device_object *device,wdm1413_irp *request){

 int32_t status=verify(device)?0:(int32_t)0xc000003eu;
 if(!status){
  *(uint32_t *)(uintptr_t)request->system_buffer^=0x5aa5fe23u;
  request->io_status.information=4;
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
