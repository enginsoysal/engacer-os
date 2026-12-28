/* Freestanding caller with dynamic Windows ABI imports. */
typedef unsigned U;typedef __UINTPTR_TYPE__ H;typedef unsigned short W;
typedef unsigned char B;
#define API __declspec(dllimport) __stdcall
#define DOC L"C:\\Users\\Owner\\Documents\\"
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
API U FreeLibrary(H);
#include "frame.h"
typedef struct {U code,flags;H nested,address;U count;H arg[15];} Record;
typedef struct {Record *record;void *context;} Packet;
typedef int (__stdcall *Callback)(Packet*);
typedef Callback (__stdcall *Install)(Callback);
typedef void (__stdcall *Raise)(U,U,U,H*);
static U out[160];
static U* volatile anchor=out;
static B input[128];

static Raise raise;
static U code;
void __cdecl raise_inside(void){raise(code,0,0,0);out[8]++;}
static int __stdcall top(Packet*p){
 out[9]++;out[10]=p->record->code;out[11]=!!p->context;
 return -1;
}
void entry(void){
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1;
 if(fresh)CloseHandle(old);
 H file=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);U n=0;
 if(!ReadFile(file,input,sizeof(input),&n,0)||n!=sizeof(input)||!CloseHandle(file))ExitProcess(57);
 H dll=LoadLibraryA("msvcrt.dll");out[2]=!!dll;










 H k=LoadLibraryA("KERNEL32.DLL");
 raise=(Raise)GetProcAddress(k,"RaiseException");
 Install install=(Install)GetProcAddress(k,"SetUnhandledExceptionFilter");
 SetLastError(0);H address=GetProcAddress(dll,"_EH_prolog");out[7]=GetLastError();
 out[3]=!!address;out[5]=fresh;out[6]=!!raise&&!!install;
 if(!out[6])goto done;
 for(U i=0;i<128;i++)((B*)(out+16))[i]=input[i];
 code=0xe1440000|(out[16+fresh]&0xffff);
 out[12]=!install(top);
#ifndef _WIN64
 if(!address)goto done;
 proc=address;
 observe();
 for(U i=0;i<48;i++)out[64+i]=snap[i];
 for(U i=0;i<8;i++)out[112+i]=observed[i];
#endif
 code^=0x8000;
 raise_inside();
 out[13]=install(0)==top;
 FreeLibrary(k);
 done:
 out[56]=FreeLibrary(dll);
 file=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(file))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
