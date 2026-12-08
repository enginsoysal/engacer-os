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
static uint8_t return_data[18]={0xcc};
static uint32_t return_used;
static __declspec(noinline) void report_return(int32_t status){
 report("WINUSB_BULK_IN=",status,return_used,return_data);
}
static unsigned open_issue(H file,unsigned code,const void *in,unsigned in_length,
                           void *out,unsigned out_length,unsigned *used){
 return DeviceIoControl(file,code,in,in_length,out,out_length,used,0)?0:GetLastError();
}
typedef struct { uint64_t status,bytes,offset; H event; } Overlapped;
typedef int (*ReadPipe)(H,uint8_t,uint8_t *,unsigned,unsigned *,void *);
__declspec(dllimport) int CancelIoEx(H,const Overlapped *);
__declspec(dllimport) H CreateThread(void *,uint64_t,unsigned (*)(void *),void *,unsigned,unsigned *);
__declspec(dllimport) H CreateEventW(void *,int,int,const uint16_t *);
__declspec(dllimport) unsigned WaitForSingleObject(H,unsigned);
__declspec(dllimport) int GetOverlappedResult(H,const Overlapped *,unsigned *,int);
__declspec(dllimport) void Sleep(unsigned);
static ReadPipe reader;
static H reader_interface;
static Overlapped cancel_request,unrelated_request;
static uint8_t cancel_data[18]={0xcc};
static unsigned cancel_result,cancel_bytes,cancel_finished;
static unsigned read_to_cancel(void *unused){
 (void)unused;
 cancel_result=reader(reader_interface,0x81,cancel_data,sizeof(cancel_data),&cancel_bytes,&cancel_request)?0:GetLastError();
 __atomic_store_n(&cancel_finished,1,__ATOMIC_RELEASE);
 return 0;
}
static void check_cancel(H file,H interface,ReadPipe read_pipe){
 reader=read_pipe;
 reader_interface=interface;
 cancel_request.event=CreateEventW(0,1,0,0);
 if(!cancel_request.event)ExitProcess(24);
 H worker=CreateThread(0,0,read_to_cancel,0,0,0);
 if(!worker)ExitProcess(25);
 Sleep(200);
 unsigned cancelled=0,wrong_error=0;
 for(unsigned i=0;i<1000&&!__atomic_load_n(&cancel_finished,__ATOMIC_ACQUIRE);++i){
  if(CancelIoEx(file,&unrelated_request))ExitProcess(26);
  wrong_error=GetLastError();
  if(wrong_error!=1168)ExitProcess(27);
  if(CancelIoEx(file,&cancel_request)){cancelled=1;break;}
  Sleep(0);
 }
 if(WaitForSingleObject(worker,10000)||!CloseHandle(worker))ExitProcess(28);
 unsigned completed=0;
 unsigned completion=GetOverlappedResult(file,&cancel_request,&completed,0)?0:GetLastError();
 if(!CloseHandle(cancel_request.event))ExitProcess(29);
 report("USB_CANCEL_POSTED=",cancelled,0,cancel_data);
 report("USB_CANCEL_OTHER=",wrong_error,0,cancel_data);
 report("USB_CANCEL_READ=",cancel_result,cancel_bytes,cancel_data);
 report("USB_CANCEL_COMPLETION=",completion,completed,cancel_data);
 report("USB_CANCEL_BUFFER=",cancel_data[0],0,cancel_data);
}
void entry(void){
 uint16_t name[40];
 uint8_t data[18];
 unsigned used=0;
 if(EngacerPublishUsbDriverW(driver,name,40)||GetLastError()!=6)ExitProcess(9);
 w8_usb_vendor_device1413 device;
 if(usb(W8_USB_INTERFACE_LIST_VENDOR1413,0,&device,sizeof(device))!=1)ExitProcess(10);
 int64_t session=usb(W8_USB_INTERFACE_OPEN1413,device.device,0,0);
 if(session<=0)ExitProcess(11);
 if(!EngacerPublishUsbDriverW(driver,name,40)){
  report("WINUSB_ENTRY_STATUS=",GetLastError(),0,data);ExitProcess(12);
 }
 H file=CreateFileW(name,0xc0000000,0,0,3,0x40000080,0);
 if(file==UINT64_MAX){
  report("WINUSB_ENTRY_STATUS=",GetLastError(),0,data);ExitProcess(13);
 }
 if(CreateFileW(name,0xc0000000,0,0,3,0x40000080,0)!=UINT64_MAX||GetLastError()!=32)ExitProcess(15);
 uint8_t sent[]={0xb2,0x55,0x18,0xa3,0,1,0x17};
 unsigned status;
#ifdef ORIGINAL_WINUSB_DLL
 H library=LoadLibraryW(L"winusb.dll");
 if(!library){report("WINUSB_ENTRY_STATUS=",GetLastError(),0,data);ExitProcess(16);}
 int (*initialize)(H,H *)=(void*)GetProcAddress(library,"WinUsb_Initialize");
 int (*descriptor)(H,uint8_t,uint8_t,uint16_t,uint8_t *,unsigned,unsigned *)=(void*)GetProcAddress(library,"WinUsb_GetDescriptor");
 int (*write_pipe)(H,uint8_t,const uint8_t *,unsigned,unsigned *,void *)=(void*)GetProcAddress(library,"WinUsb_WritePipe");
 int (*read_pipe)(H,uint8_t,uint8_t *,unsigned,unsigned *,void *)=(void*)GetProcAddress(library,"WinUsb_ReadPipe");
 int (*release)(H)=(void*)GetProcAddress(library,"WinUsb_Free");
 if(!initialize||!descriptor||!write_pipe||!read_pipe||!release)ExitProcess(17);
 H interface=0;
 status=initialize(file,&interface)?0:GetLastError();
 report("WINUSB_ENTRY_STATUS=",status,0,data);
 if(status||!interface)ExitProcess(18);
 status=descriptor(interface,1,0,0,data,sizeof(data),&used)?0:GetLastError();
 report("WINUSB_DESCRIPTOR=",status,used,data);
 check_cancel(file,interface,read_pipe);
 status=write_pipe(interface,2,sent,sizeof(sent),&used,0)?0:GetLastError();
 report("WINUSB_BULK_OUT=",status,used,sent);
 status=read_pipe(interface,0x81,return_data,sizeof(return_data),&return_used,0)?0:GetLastError();
 report_return(status);
 if(!release(interface))ExitProcess(19);
#else
 const uint8_t iface[2]={0,0};
 status=open_issue(file,0x0350c068,iface,2,data,2,&used);
 report("WINUSB_INTERFACE=",status,used,data);
 const uint8_t descriptor[4]={1,0,0,0};
 status=open_issue(file,0x0350c004,descriptor,4,data,18,&used);
 report("WINUSB_ENTRY_STATUS=",status,0,data);
 report("WINUSB_DESCRIPTOR=",status,used,data);
 uint8_t write_pipe[2]={0,2};
 uint8_t read_pipe[2]={0,0x81};
 status=open_issue(file,0x03508021,write_pipe,2,sent,sizeof(sent),&used);
 report("WINUSB_BULK_OUT=",status,used,sent);
 status=open_issue(file,0x0350401e,read_pipe,2,return_data,sizeof(return_data),&return_used);
 report_return(status);
#endif
 if(!CloseHandle(file))ExitProcess(20);
 if(usb(W8_USB_INTERFACE_CURRENT1413,0,0,0))ExitProcess(21);
 if(open_issue(file,0x0350c004,0,0,data,18,&used)!=6)ExitProcess(22);
 if(CreateFileW(name,0xc0000000,0,0,3,0x40000080,0)!=UINT64_MAX)ExitProcess(23);
 report("WINUSB_LIFETIME=",0,0,data);
 ExitProcess(0);
}
void *volatile relocation_anchor=(void*)entry;