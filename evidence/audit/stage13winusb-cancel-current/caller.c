#include <stdint.h>
#include <engine/windows8.h>
#include <engine/windows/usb_interface1413.h>
typedef uint64_t H;
__declspec(dllimport) H CreateThread(void*,uint64_t,unsigned(*)(void*),void*,unsigned,unsigned*);
__declspec(dllimport) unsigned WaitForSingleObject(H,unsigned);
__declspec(dllimport) int CloseHandle(H);
__declspec(dllimport) int CancelSynchronousIo(H);
__declspec(dllimport) void Sleep(unsigned);
__declspec(dllimport) int32_t EngacerDriverControlExW(const uint16_t*,unsigned,const void*,uint32_t,void*,uint32_t,uint32_t*);
__declspec(dllimport) int WriteFile(H,const void*,unsigned,unsigned*,void*);
__declspec(dllimport) H GetStdHandle(unsigned);
__declspec(dllimport) __declspec(noreturn) void ExitProcess(unsigned);
static int64_t usb(unsigned op,uint64_t token,void *out,uint64_t length){
 register uint64_t fourth __asm__("r10")=length;register uint64_t fifth __asm__("r8")=0;
 uint64_t call=W8_SYS_USB_INTERFACE1413;
 __asm__ volatile("int $0x80" : "+a"(call) : "D"((uint64_t)op),"S"(token),
                  "d"((uintptr_t)out),"r"(fourth),"r"(fifth) : "memory","rcx","r11");
 return (int64_t)call;
}
static const uint16_t driver[]=L"C:\\Program Files\\7-Zip\\winusb.sys";
static const uint8_t read_pipe[2]={0,0x81};
static uint8_t read_data[18]={0xcc};static uint32_t read_used;static int32_t read_status;
static unsigned read_done;
static void report(const char *label,uint32_t status,unsigned count,const uint8_t *bytes){
 char line[80];unsigned length=0;static const char digits[]="0123456789abcdef";
 while(*label)line[length++]=*label++;
 for(unsigned i=0;i<8;i++)line[length++]=digits[(status>>(28-4*i))&15];
 line[length++]=' ';line[length++]=digits[(count>>4)&15];line[length++]=digits[count&15];
 for(unsigned i=0;i<count&&i<18;i++){line[length++]=' ';line[length++]=digits[bytes[i]>>4];line[length++]=digits[bytes[i]&15];}
 line[length++]='\n';unsigned written;
 if(!WriteFile(GetStdHandle((unsigned)-11),line,length,&written,0)||written!=length)ExitProcess(14);
}
static unsigned read_pending(void *unused){
 (void)unused;read_status=EngacerDriverControlExW(driver,0x0350401e,read_pipe,2,read_data,sizeof(read_data),&read_used);
 __atomic_store_n(&read_done,1,__ATOMIC_RELEASE);return 0;
}
void entry(void){
 uint8_t data[18];uint32_t used=0;const uint8_t iface[2]={0,0},descriptor[4]={1,0,0,0};
 int32_t status=EngacerDriverControlExW(driver,0x0350c068,iface,2,data,2,&used);
 report("WINUSB_NO_SESSION=",status,used,data);
 if(status!=(int32_t)0xc0000022u||used)ExitProcess(9);
 w8_usb_vendor_device1413 device;
 if(usb(W8_USB_INTERFACE_LIST_VENDOR1413,0,&device,sizeof(device))!=1)ExitProcess(10);
 int64_t session=usb(W8_USB_INTERFACE_OPEN1413,device.device,0,0);if(session<=0)ExitProcess(11);
 status=EngacerDriverControlExW(driver,0x0350c004,descriptor,4,data,18,&used);
 report("WINUSB_ENTRY_STATUS=",status,0,data);report("WINUSB_DESCRIPTOR=",status,used,data);
 const uint8_t write_pipe[2]={0,2};
 uint8_t sent[]={0xb5,0x0b,0xe1,0x9f,0xc4,0xf8,0xc8,0xd2,0xe6,0x41,0x21,0x7e,0x7e};
 status=EngacerDriverControlExW(driver,0x03508021,write_pipe,2,sent,sizeof(sent),&used);
 report("WINUSB_BULK_OUT=",status,used,sent);
 H reader=CreateThread(0,0,read_pending,0,0,0);if(!reader)ExitProcess(15);
 // Let the guest submit the IN request before asking Windows to cancel it.
 Sleep(500);
 unsigned cancelled=0;
 for(unsigned i=0;i<1000&&!__atomic_load_n(&read_done,__ATOMIC_ACQUIRE);i++){
  if(CancelSynchronousIo(reader)){cancelled=1;break;}Sleep(0);
 }
 if(WaitForSingleObject(reader,10000)||!CloseHandle(reader))ExitProcess(16);
 report("WINUSB_CANCEL_API=",cancelled,0,read_data);
 report("WINUSB_CANCEL_RESULT=",(uint32_t)read_status,read_used,read_data);
 report("WINUSB_CANCEL_BUFFER=",read_data[0],0,read_data);
 read_status=EngacerDriverControlExW(driver,0x0350401e,read_pipe,2,read_data,sizeof(read_data),&read_used);
 report("WINUSB_BULK_IN=",(uint32_t)read_status,read_used,read_data);
 if(usb(W8_USB_INTERFACE_CLOSE1413,(uint64_t)session,0,0))ExitProcess(13);
 ExitProcess(0);
}
void *volatile relocation_anchor=(void*)entry;
