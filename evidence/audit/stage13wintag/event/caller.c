#include <stdint.h>

typedef uint64_t Handle;
typedef struct { uint64_t status, bytes, offset; Handle event; } Overlapped;
__declspec(dllimport) Handle CreateFileW(const unsigned short *,unsigned,unsigned,void *,unsigned,unsigned,Handle);
__declspec(dllimport) Handle CreateEventA(const void *,int,int,const char *);
__declspec(dllimport) int ResetEvent(Handle);
__declspec(dllimport) unsigned WaitForSingleObject(Handle,unsigned);
__declspec(dllimport) int DeviceIoControl(Handle,unsigned,void *,unsigned,void *,unsigned,unsigned *,Overlapped *);
__declspec(dllimport) int GetOverlappedResult(Handle,const Overlapped *,unsigned *,int);
__declspec(dllimport) unsigned GetLastError(void);
__declspec(dllimport) int CloseHandle(Handle);
__declspec(dllimport) Handle GetStdHandle(unsigned);
__declspec(dllimport) int WriteFile(Handle,const void *,unsigned,unsigned *,void *);
__declspec(dllimport) __declspec(noreturn) void ExitProcess(unsigned);

static unsigned test(void) {
 Handle a=CreateEventA(0,1,0,0),b=CreateEventA(0,1,0,0);
 if(!a||!b||a==b||(a&3)||(b&3))return 1;
 Handle file=CreateFileW(L"C:\\Program Files\\7-Zip\\7zFM.exe",0x80000000u,1,0,3,0x40000080u,0);
 if(file==UINT64_MAX)return 2;
 Overlapped operation={.event=b|1};
 uint16_t compression=UINT16_MAX;
 if(!DeviceIoControl(file,0x9003c,0,0,&compression,2,0,&operation))return 3;
 if(WaitForSingleObject(a,0)!=258||WaitForSingleObject(b,0)!=0)return 4;
 unsigned bytes=0;
 if(!GetOverlappedResult(file,&operation,&bytes,0)||bytes!=2||compression)return 5;
 operation=(Overlapped){.event=b|1};
 if(DeviceIoControl(file,0x0350c068,0,0,0,0,0,&operation)||GetLastError()!=5)return 6;
 if(GetOverlappedResult(file,&operation,&bytes,0)||GetLastError()!=5)return 7;
 if(!ResetEvent(b|1)||WaitForSingleObject(b,0)!=258)return 8;
 if(!CloseHandle(b|1)||WaitForSingleObject(b,0)!=UINT32_MAX)return 9;
 if(!CloseHandle(a)||!CloseHandle(file))return 10;
 return 0;
}
void entry(void) {
 unsigned result=test();
 char line[]="EVENT_FLAGS_RESULT=00\n";
 const char *digits="0123456789abcdef";
 line[19]=digits[result>>4];
 line[20]=digits[result&15];
 unsigned written;
 WriteFile(GetStdHandle((unsigned)-11),line,sizeof(line)-1,&written,0);
 ExitProcess(result);
}
void *volatile relocation_anchor=(void*)entry;
