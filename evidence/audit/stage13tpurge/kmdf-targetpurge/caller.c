#include <stdint.h>
#include <engine/windows8.h>
#include <engine/windows/usb_interface1413.h>
typedef uint64_t H;
__declspec(dllimport) int32_t EngacerDriverControlW(const uint16_t*,unsigned,uint32_t*);
__declspec(dllimport) int WriteFile(H,const void*,unsigned,unsigned*,void*);
__declspec(dllimport) H GetStdHandle(unsigned);
__declspec(dllimport) __declspec(noreturn) void ExitProcess(unsigned);
__declspec(dllimport) int RegCreateKeyExW(H,const uint16_t *,unsigned,void *,unsigned,unsigned,void *,H *,unsigned *);
__declspec(dllimport) int RegOpenKeyExW(H,const uint16_t *,unsigned,unsigned,H *);
__declspec(dllimport) int RegQueryValueExW(H,const uint16_t *,void *,unsigned *,void *,unsigned *);
__declspec(dllimport) int RegSetValueExW(H,const uint16_t *,unsigned,unsigned,const void *,unsigned);
__declspec(dllimport) int RegCloseKey(H);
static const uint32_t expected=0xa47319deu, child_expected=0x5c832a01u;
static uint16_t *hex16(uint16_t *dest,uint32_t number,unsigned width){
 const uint16_t chars[]=L"0123456789ABCDEF";
 while(width)*dest++=chars[number>>(4*--width)&15];
 return dest;
}
static void print(const char *text,unsigned size){
 unsigned written;
 if(!WriteFile(GetStdHandle((unsigned)-11),text,size,&written,0)||written!=size)ExitProcess(15);
}
static void seed_registry(const w8_usb_interface1413 *snapshot){
 uint16_t path[600]=L"Software\\Engacer\\Devices\\USB\\";
 uint16_t *end=path;
 while(*end)end++;
 end=hex16(end,snapshot->controller_bdf,8);
 end=hex16(end,snapshot->port,8);
 end=hex16(end,snapshot->route,8);
 *end++=92;
 end=hex16(end,snapshot->vendor,4);
 end=hex16(end,snapshot->product,4);
 end=hex16(end,snapshot->revision,4);
 end=hex16(end,snapshot->interface_number,2);
 for(unsigned i=0;i<snapshot->serial_units;i++){
  if(!(i%32))*end++=92;
  end=hex16(end,snapshot->serial[i],4);
 }
 *end=0;
 H key=0;
 int status=RegOpenKeyExW(0x80000001u,path,0,0x2001du,&key);
 if(status==2){
  if(RegCreateKeyExW(0x80000001u,path,0,0,0,0x2001fu,0,&key,0)||
     RegSetValueExW(key,L"TestNumber",0,4,&expected,sizeof(expected))||
     RegSetValueExW(key,L"WrongType",0,3,&expected,sizeof(expected)))ExitProcess(16);
  H child=0;
  if(RegCreateKeyExW(key,L"Settings\\Advanced",0,0,0,3,0,&child,0)||
     RegSetValueExW(child,L"TestNumber",0,4,&child_expected,sizeof(child_expected))||
     RegCloseKey(child))ExitProcess(19);
  static const char seeded[]="REGISTRY_SEEDED\n";
  print(seeded,sizeof(seeded)-1);
 }else{
  uint32_t value=0;unsigned size=4,type=0;
  if(status||RegQueryValueExW(key,L"TestNumber",0,&type,&value,&size)||type!=4||size!=4||value!=expected)
   ExitProcess(17);
  static const char persisted[]="REGISTRY_PERSISTED\n";
  print(persisted,sizeof(persisted)-1);
 }
 if(RegCloseKey(key))ExitProcess(18);
}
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
 seed_registry(&device.identity);
 uint32_t result=0x613a500cu;
 if(EngacerDriverControlW(L"C:\\Program Files\\7-Zip\\Kmdf.sys",0x80002000,&result)||result!=(expected^0x613a500cu))ExitProcess(12);
 if(EngacerDriverControlW(L"C:\\Program Files\\7-Zip\\Kmdf.sys",0x80002004,&result)!=(int32_t)0xc0000022u)ExitProcess(19);
 if(EngacerDriverControlW(L"C:\\Program Files\\7-Zip\\Kmdf.sys",0x80002008,&result)!=(int32_t)0xc000003eu)ExitProcess(20);
 if(EngacerDriverControlW(L"C:\\Program Files\\7-Zip\\Kmdf.sys",0x8000200c,&result)!=(int32_t)0xc000003eu)ExitProcess(21);
 if(EngacerDriverControlW(L"C:\\Program Files\\7-Zip\\Kmdf.sys",0x80002010,&result)!=(int32_t)0xc0000120u)ExitProcess(22);
 if(EngacerDriverControlW(L"C:\\Program Files\\7-Zip\\Kmdf.sys",0x80002014,&result)||result!=0x7d662e19u)ExitProcess(23);
 if(EngacerDriverControlW(L"C:\\Program Files\\7-Zip\\Kmdf.sys",0x80002018,&result)||result!=7)ExitProcess(24);
 if(EngacerDriverControlW(L"C:\\Program Files\\7-Zip\\Kmdf.sys",0x8000201c,&result)!=(int32_t)0xc0000120u)ExitProcess(25);
 if(usb(W8_USB_INTERFACE_CLOSE1413,session,0,0))ExitProcess(13);
 static const char message[]="M1413_WDF_TARGETPURGE_PASS\n";
 unsigned written;
 if(!WriteFile(GetStdHandle((unsigned)-11),message,sizeof(message)-1,&written,0))ExitProcess(14);
 ExitProcess(0);
}
void *volatile relocation_anchor=(void*)entry;
void *memcpy(void *target,const void *source,uint64_t size){
 volatile uint8_t *out=target;
 const volatile uint8_t *in=source;
 while(size--)*out++=*in++;
 return target;
}
