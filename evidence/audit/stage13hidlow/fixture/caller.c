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
static void hex4(uint16_t *text,uint16_t value){
 static const uint16_t digits[]=L"0123456789ABCDEF";
 for(unsigned i=0;i<4;i++)text[i]=digits[(value>>(12-4*i))&15u];
}
static uint16_t descriptor_word(const uint8_t *bytes){
 return (uint16_t)(bytes[0]|((uint16_t)bytes[1]<<8));
}
static uint16_t actual[64];
static uint16_t expected[]=L"USB\\VID_0000&PID_0000&REV_0000\0USB\\VID_0000&PID_0000\0";
static w8_usb_descriptors1413 descriptors;
void entry(void){
 w8_usb_vendor_device1413 device;
 if(usb(W8_USB_INTERFACE_LIST_VENDOR1413,0,&device,sizeof(device))!=1)ExitProcess(10);
 int64_t session=usb(W8_USB_INTERFACE_OPEN1413,device.device,0,0);
 if(session<=0)ExitProcess(11);
 if(usb(W8_USB_INTERFACE_DESCRIPTORS1413,session,&descriptors,sizeof(descriptors))||
    descriptors.device[0]!=18||descriptors.device[1]!=1)ExitProcess(12);
 uint16_t vendor=descriptor_word(descriptors.device+8);
 uint16_t product=descriptor_word(descriptors.device+10);
 uint16_t revision=descriptor_word(descriptors.device+12);
 hex4(expected+8,vendor);
 hex4(expected+17,product);
 hex4(expected+26,revision);
 hex4(expected+39,vendor);
 hex4(expected+48,product);
 uint32_t used=0;
 uint32_t status=EngacerDriverControlExW(L"C:\\Program Files\\7-Zip\\fixture.sys",0x80002000,0,0,actual,sizeof(actual),&used);
 if(!status){
  if(used!=sizeof(expected))status=0xc000003eu;
  for(unsigned i=0;i<sizeof(expected)/2;i++)if(actual[i]!=expected[i])status=0xc000003eu;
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
