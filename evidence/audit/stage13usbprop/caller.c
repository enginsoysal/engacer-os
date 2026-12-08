#include <stdint.h>
typedef uint64_t H;
__declspec(dllimport) H CreateFileW(const uint16_t *,unsigned,unsigned,void *,unsigned,unsigned,H);
__declspec(dllimport) int CloseHandle(H);
__declspec(dllimport) unsigned GetLastError(void);
__declspec(dllimport) int DeviceIoControl(H,unsigned,const void *,unsigned,void *,unsigned,unsigned *,void *);
__declspec(dllimport) H LoadLibraryW(const uint16_t *);
__declspec(dllimport) void *GetProcAddress(H,const char *);
__declspec(dllimport) int WriteFile(H,const void*,unsigned,unsigned*,void*);
__declspec(dllimport) H GetStdHandle(unsigned);
__declspec(dllimport) __declspec(noreturn) void ExitProcess(unsigned);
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
__declspec(dllimport) unsigned CM_Get_Device_Interface_List_SizeW(unsigned *,const void *,const uint16_t *,unsigned);
__declspec(dllimport) unsigned CM_Get_Device_Interface_ListW(const void *,const uint16_t *,uint16_t *,unsigned,unsigned);
static const uint8_t class_guid[16]={0x99,0x4c,0x4c,0x56,0xcc,0x1d,0x8e,0x44,0x88,0x02,0xc0,0x83,0x6a,0xe6,0xda,0x38};
#ifndef EMPTY_INVENTORY
static uint8_t returned[18];
#endif
void entry(void){
 unsigned units=0,used=0;
 uint16_t names[120];
 uint8_t other[16]={0};
 unsigned rc=CM_Get_Device_Interface_List_SizeW(&units,other,0,0);
 if(rc||units!=1||CM_Get_Device_Interface_ListW(other,0,names,1,0)||names[0])ExitProcess(10);
 rc=CM_Get_Device_Interface_List_SizeW(&units,class_guid,0,0);
 report("USB_DISCOVERY_SIZE=",rc,0,0);
 report("USB_DISCOVERY_UNITS=",units,0,0);
#ifdef EMPTY_INVENTORY
 if(rc||units!=1||CM_Get_Device_Interface_ListW(class_guid,0,names,1,0)||names[0])ExitProcess(11);
 report("USB_DISCOVERY_EMPTY=",0,0,0);
#else
 if(rc||units<=1||units>120)ExitProcess(11);
 names[0]=0xffff;
 if(CM_Get_Device_Interface_ListW(class_guid,0,names,1,0)!=0x1a||names[0]!=0xffff)ExitProcess(12);
 rc=CM_Get_Device_Interface_ListW(class_guid,0,names,units,0);
 if(rc||!names[0]||names[units-1]||names[units-2])ExitProcess(13);
 report("USB_DISCOVERY_FOUND=",0,0,0);
 H file=CreateFileW(names,0xc0000000,0,0,3,0x40000080,0);
 if(file==UINT64_MAX){report("WINUSB_ENTRY_STATUS=",GetLastError(),0,0);ExitProcess(14);}
 H dll=LoadLibraryW(L"winusb.dll");
 if(!dll)ExitProcess(15);
 int (*init)(H,H *)=(void*)GetProcAddress(dll,"WinUsb_Initialize");
 int (*descriptor)(H,uint8_t,uint8_t,uint16_t,uint8_t *,unsigned,unsigned *)=(void*)GetProcAddress(dll,"WinUsb_GetDescriptor");
 int (*write_pipe)(H,uint8_t,const uint8_t *,unsigned,unsigned *,void *)=(void*)GetProcAddress(dll,"WinUsb_WritePipe");
 int (*read_pipe)(H,uint8_t,uint8_t *,unsigned,unsigned *,void *)=(void*)GetProcAddress(dll,"WinUsb_ReadPipe");
 int (*release)(H)=(void*)GetProcAddress(dll,"WinUsb_Free");
 if(!init||!descriptor||!write_pipe||!read_pipe||!release)ExitProcess(16);
 H interface=0;
 int status=init(file,&interface)?0:GetLastError();
 report("WINUSB_ENTRY_STATUS=",status,0,0);
 if(status||!interface)ExitProcess(17);
 uint8_t data[18],sent[]={0xb2,0x55,0x18,0xa3,0,1,0x17};
 status=descriptor(interface,1,0,0,data,sizeof(data),&used)?0:GetLastError();
 report("WINUSB_DESCRIPTOR=",status,used,data);
 status=write_pipe(interface,2,sent,sizeof(sent),&used,0)?0:GetLastError();
 report("WINUSB_BULK_OUT=",status,used,sent);
 status=read_pipe(interface,0x81,returned,sizeof(returned),&used,0)?0:GetLastError();
 report("WINUSB_BULK_IN=",status,used,returned);
 if(!release(interface)||!CloseHandle(file))ExitProcess(18);
 if(CloseHandle(file)||GetLastError()!=6)ExitProcess(19);
 report("WINUSB_LIFETIME=",0,0,0);
#endif
 ExitProcess(0);
}
void *volatile relocation_anchor=(void*)entry;