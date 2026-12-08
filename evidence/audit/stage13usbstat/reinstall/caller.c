#include <stdint.h>
#include <engine/windows8.h>
#include <engine/windows/usb_interface1413.h>
typedef uint64_t H;
__declspec(dllimport) int EngacerPublishUsbDriverW(const uint16_t *,uint16_t *,unsigned);
__declspec(dllimport) H CreateFileW(const uint16_t *,unsigned,unsigned,void *,unsigned,unsigned,H);
__declspec(dllimport) int CloseHandle(H);
__declspec(dllimport) unsigned GetLastError(void);
__declspec(dllimport) int DeviceIoControl(H,unsigned,const void *,unsigned,void *,unsigned,unsigned *,void *);
__declspec(dllimport) H LoadLibraryW(const uint16_t *);
__declspec(dllimport) void *GetProcAddress(H,const char *);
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
static const uint16_t driver[]=L"C:\\Program Files\\7-Zip\\winusb.sys";
static void report(const char *label, uint32_t status, unsigned count, const uint8_t *bytes){
 char line[104]; unsigned length=0;
 static const char digits[]="0123456789abcdef";
 while(*label)line[length++]=*label++;
 for(unsigned i=0;i<8;i++)line[length++]=digits[(status>>(28-4*i))&15];
 line[length++]=' ';
 line[length++]=digits[(count>>4)&15]; line[length++]=digits[count&15];
 for(unsigned i=0;i<count&&i<18;i++){
  line[length++]=' '; line[length++]=digits[bytes[i]>>4]; line[length++]=digits[bytes[i]&15];
 }
 line[length++]='\n';
 unsigned written;
 if(!WriteFile(GetStdHandle((unsigned)-11),line,length,&written,0)||written!=length)ExitProcess(14);
}
#ifndef OLD_SESSION
#define OLD_SESSION 0ULL
#endif
static H open_usb(const uint16_t *name){
 return CreateFileW(name,0xc0000000,0,0,3,0x40000080,0);
}
void entry(void){
 unsigned used=0;
 uint8_t data[18]={0};
 uint16_t name[40];
 w8_usb_vendor_device1413 device;
 if(usb(W8_USB_INTERFACE_LIST_VENDOR1413,0,&device,sizeof(device))!=1)ExitProcess(10);
 int64_t session=usb(W8_USB_INTERFACE_OPEN1413,device.device,0,0);
 if(session<=0)ExitProcess(11);
 if(!EngacerPublishUsbDriverW(driver,name,40))ExitProcess(12);
 H file=open_usb(name);
 if(file==UINT64_MAX||file!=(H)session)ExitProcess(13);
 report("WINUSB_SESSION_HIGH=",file>>32,0,data);
 report("WINUSB_SESSION_LOW=",file,0,data);
 if(OLD_SESSION){
  const uint8_t descriptor_request[4]={1,0,0,0};
  if(DeviceIoControl(OLD_SESSION,0x0350c004,descriptor_request,4,data,18,&used,0))ExitProcess(15);
  report("WINUSB_STALE_CONTROL=",GetLastError(),used,data);
  if(CloseHandle(OLD_SESSION))ExitProcess(16);
  report("WINUSB_STALE_CLOSE=",GetLastError(),0,data);
  unsigned units=0;
  while(name[units]&&units<39)++units;
  if(units<16)ExitProcess(17);
  static const uint16_t digits[]=L"0123456789abcdef";
  for(unsigned i=0;i<16;++i)name[units-16+i]=digits[(OLD_SESSION>>(60-4*i))&15u];
  if(open_usb(name)!=UINT64_MAX)ExitProcess(18);
  report("WINUSB_STALE_LINK=",GetLastError(),0,data);
 }
 H dll=LoadLibraryW(L"winusb.dll");
 if(!dll)ExitProcess(19);
 int (*init)(H,H *)=(void*)GetProcAddress(dll,"WinUsb_Initialize");
 int (*descriptor)(H,uint8_t,uint8_t,uint16_t,uint8_t *,unsigned,unsigned *)=(void*)GetProcAddress(dll,"WinUsb_GetDescriptor");
 int (*release)(H)=(void*)GetProcAddress(dll,"WinUsb_Free");
 if(!init||!descriptor||!release)ExitProcess(20);
 H iface=0;
 if(!init(file,&iface)||!iface)ExitProcess(21);
 if(!descriptor(iface,1,0,0,data,sizeof(data),&used)||used!=18||data[0]!=18||data[1]!=1)ExitProcess(22);
 report("WINUSB_NEW_DESCRIPTOR=",0,used,data);
 if(!release(iface)||!CloseHandle(file))ExitProcess(23);
 ExitProcess(0);
}
void *volatile relocation_anchor=(void*)entry;