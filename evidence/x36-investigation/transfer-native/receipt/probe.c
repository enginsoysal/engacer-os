/* Freestanding Windows caller. COMCTL32 InitCommonControls is linked by ordinal only. */
typedef unsigned U;typedef __UINTPTR_TYPE__ H;typedef unsigned short W;typedef unsigned char B;
#define API __declspec(dllimport) __stdcall
#define DOC L"C:\\Users\\Owner\\Documents\\"
#define PROGRESS L"msctls_progress32"
#define UNKNOWN L"ProgressClassAbsentQA"
API void ExitProcess(U);
API U GetCurrentProcessId(void);
API U WriteFile(H,const void*,U,U*,void*);
API U ReadFile(H,void*,U,U*,void*);
API H CreateFileW(const W*,U,U,void*,U,U,H);
API U CloseHandle(H);
API H GetStdHandle(int);
API U GetLastError(void);
API void SetLastError(U);
API H LoadLibraryA(const char*);
API H GetProcAddress(H,const char*);
API void Sleep(U);
API void InitCommonControls(void);
typedef struct {U style;H proc;int clsExtra,winExtra;H instance,icon,cursor,background;const W *menu,*name;} Class;
_Static_assert(sizeof(Class)==(sizeof(H)==4?40:72),"WNDCLASSW");
typedef U (__stdcall *Init)(U*);
typedef U (__stdcall *Info)(H,const W*,Class*);
typedef H (__stdcall *Create)(U,const W*,const W*,U,int,int,int,int,H,H,H,void*);
typedef U (__stdcall *Window)(H);
typedef H (__stdcall *Send)(H,U,H,H);

typedef U (__stdcall *Temp)(U,W*);
typedef U (__stdcall *Mk)(const W*,void*);
typedef U (__stdcall *Unary)(const W*);


#define PR L"C:\\Program Files"
#define DIR PR L"\\QAReceipt"
static const B payload[]={
#include "payload.h"
};
static U write(const W *path,const void *p,U bytes){
 H f=CreateFileW(path,0x40000000,1,0,1,128,0);if(f==(H)-1)return GetLastError();
 U n=0;if(!WriteFile(f,p,bytes,&n,0)||n!=bytes)return GetLastError()+10000;
 if(!CloseHandle(f))return GetLastError()+20000;return 0;
}
void entry(void){
 H k32=LoadLibraryA("KERNEL32.dll");
 Mk mk=(Mk)GetProcAddress(k32,"CreateDirectoryW");
 if(!mk)ExitProcess(81);
 InitCommonControls();
 if(!mk(PR,0)&&GetLastError()!=183)ExitProcess(83);
 if(!mk(DIR,0))ExitProcess(84);
 if(write(DIR L"\\install.log","installer returned success",26))ExitProcess(85);
 if(write(DIR L"\\result.exe",payload,sizeof payload))ExitProcess(86);
 Sleep(3500);
 ExitProcess(0);
}
