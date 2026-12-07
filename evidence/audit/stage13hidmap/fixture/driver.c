#include <engine/windows/wdm1413.h>
#include <engine/windows8.h>
__declspec(dllimport) void *ExAllocatePool2(uint64_t,size_t,uint32_t);
__declspec(dllimport) void ExFreePoolWithTag(void *,uint32_t);
__declspec(dllimport) wdm1413_mdl *IoAllocateMdl(void *,uint32_t,uint8_t,uint8_t,wdm1413_irp *);
__declspec(dllimport) void IoFreeMdl(wdm1413_mdl *);
__declspec(dllimport) void IoBuildPartialMdl(wdm1413_mdl *,wdm1413_mdl *,void *,uint32_t);
__declspec(dllimport) void MmProbeAndLockPages(wdm1413_mdl *,uint8_t,unsigned);
__declspec(dllimport) void MmUnlockPages(wdm1413_mdl *);
__declspec(dllimport) void *MmMapLockedPagesSpecifyCache(wdm1413_mdl *,uint8_t,unsigned,void *,unsigned,unsigned);
__declspec(dllimport) void MmUnmapLockedPages(void *,wdm1413_mdl *);
__declspec(dllimport) void IofCompleteRequest(wdm1413_irp *,uint8_t);
static int64_t access(void *address,unsigned bits){
 register uint64_t fourth __asm__("r10")=0;
 register uint64_t fifth __asm__("r8")=0;
 uint64_t call=W8_SYS_ACCESS;
 __asm__ volatile("int $0x80" : "+a"(call)
                  : "D"((uintptr_t)address),"S"(UINT64_C(1)),"d"((uint64_t)bits),
                    "r"(fourth),"r"(fifth) : "memory","rcx","r11");
 return (int64_t)call;
}
static unsigned verify(void){
 const uint32_t tag=0x46544c4du;
 uint8_t *buffer=ExAllocatePool2(0x40,8192,tag);
 if(!buffer)return 0;
 wdm1413_mdl *root=IoAllocateMdl(buffer+37,8010,0,0,0);
 wdm1413_mdl *child=IoAllocateMdl(buffer+4080,200,0,0,0);
 if(!root||!child)return 0;
 unsigned valid=!MmMapLockedPagesSpecifyCache(root,0,1,0,0,16);
 MmProbeAndLockPages(root,1,1);
 valid&=!MmMapLockedPagesSpecifyCache(root,1,1,0,0,16);
 valid&=!MmMapLockedPagesSpecifyCache(root,0,0,0,0,16);
 for(unsigned i=0;i<8192;i++)buffer[i]=(uint8_t)(i*19u+73u);
 uint8_t *view=MmMapLockedPagesSpecifyCache(root,0,1,0,0,16);
 if(!view||view==buffer+37)return 0;
 valid&=root->mapped_system_va==(uintptr_t)view;
 valid&=access(view,3)==0&&access(view,4)!=0;
 for(unsigned i=0;i<8010;i++)valid&=view[i]==buffer[i+37];
 view[4060]^=0x55;
 valid&=buffer[4097]==(uint8_t)((4097u*19u+73u)^0x55);
 buffer[4080]^=0x6a;
 valid&=view[4043]==buffer[4080];
 IoBuildPartialMdl(root,child,buffer+4080,200);
 valid&=child->mapped_system_va==(uintptr_t)(view+4043);
 IoFreeMdl(child);
 MmUnmapLockedPages(view,root);
 valid&=!root->mapped_system_va&&access(view,1)!=0&&buffer[4080]==(uint8_t)((4080u*19u+73u)^0x6a);
 view=MmMapLockedPagesSpecifyCache(root,0,1,0,0,0x80000010u);
 if(!view)return 0;
 valid&=access(view,1)==0&&access(view,2)!=0&&access(view,4)!=0;
 MmUnlockPages(root);
 valid&=!root->mapped_system_va&&access(view,1)!=0;
 IoFreeMdl(root);
 ExFreePoolWithTag(buffer,tag);
 return valid;
}
static int32_t dispatch(wdm1413_device_object *device,wdm1413_irp *request){
 (void)device;
 int32_t status=verify()?0:(int32_t)0xc000003eu;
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
