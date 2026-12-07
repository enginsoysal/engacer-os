#include <stdint.h>
#include <engine/windows8.h>
#include <engine/windows/usb_interface1413.h>
typedef uint64_t H;
__declspec(dllimport) int32_t EngacerDriverControlW(const uint16_t*,unsigned,uint32_t*);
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
 uint32_t data=0xf44523deu;
 int32_t status=EngacerDriverControlW(L"C:\\Program Files\\7-Zip\\winusb.sys",0x80002000,&data);
 if(usb(W8_USB_INTERFACE_CLOSE1413,session,0,0))ExitProcess(13);
 char message[]="WINUSB_ENTRY_STATUS=00000000\n";
 static const char hex[]="0123456789abcdef";
 for(unsigned i=0;i<8;i++)message[20+i]=hex[((uint32_t)status>>((7-i)*4))&15];
 unsigned written;
 if(!WriteFile(GetStdHandle((unsigned)-11),message,sizeof(message)-1,&written,0))ExitProcess(14);
 ExitProcess(0);
}
void *volatile relocation_anchor=(void*)entry;
