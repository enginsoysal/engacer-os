#include <stdint.h>
#include <engine/windows8.h>
#include <engine/windows/usb_interface1413.h>
typedef uint64_t H;
__declspec(dllimport) int32_t EngacerDriverControlExW(const uint16_t*,unsigned,const void*,uint32_t,void*,uint32_t,uint32_t*);
__declspec(dllimport) int WriteFile(H,const void*,unsigned,unsigned*,void*);
__declspec(dllimport) H GetStdHandle(unsigned);
__declspec(dllimport) __declspec(noreturn) void ExitProcess(unsigned);
static int64_t usb(unsigned op,uint64_t token,void *out,uint64_t length){
 register uint64_t fourth __asm__("r10")=length;
 register uint64_t fifth __asm__("r8")=0;
 uint64_t call=W8_SYS_USB_INTERFACE1413;
 __asm__ volatile("int $0x80" : "+a"(call)
                  : "D"((uint64_t)op),"S"(token),"d"((uintptr_t)out),
                    "r"(fourth),"r"(fifth) : "memory","rcx","r11");
 return (int64_t)call;
}
void entry(void){
 w8_usb_vendor_device1413 device;
 if(usb(W8_USB_INTERFACE_LIST_VENDOR1413,0,&device,sizeof(device))!=1)ExitProcess(10);
 int64_t session=usb(W8_USB_INTERFACE_OPEN1413,device.device,0,0);
 if(session<=0)ExitProcess(11);
 uint32_t used=0,status=0,state=99;
 static const uint32_t powers[]={0x6E742203u,0};
 static const uint32_t states[]={0,0};
 for(unsigned i=0;i<2;i++){
  uint32_t power=powers[i];
  status=EngacerDriverControlExW(L"C:\\Program Files\\7-Zip\\fixture.sys",0x80002000,&power,4,0,0,&used);
  if(status)break;
  if(usb(W8_USB_INTERFACE_LINK_STATE1413,session,&state,sizeof(state))||state!=states[i]){
   status=0xc000003eu+i;
   break;
  }
 }
 if(usb(W8_USB_INTERFACE_CLOSE1413,session,0,0))ExitProcess(13);
 char line[]="WDM_DEVICE_TEST_STATU=00000000\n";
 static const char digits[]="0123456789abcdef";
 for(unsigned i=0;i<8;i++)line[22+i]=digits[(status>>(28-4*i))&15];
 unsigned written;
 if(!WriteFile(GetStdHandle((unsigned)-11),line,sizeof(line)-1,&written,0))ExitProcess(14);
 ExitProcess(status!=0);
}
void *volatile relocation_anchor=(void*)entry;
