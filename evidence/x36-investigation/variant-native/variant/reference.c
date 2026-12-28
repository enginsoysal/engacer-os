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
#include "measure.h"
static U report[106];
void entry(void){
 H dll=LoadLibraryA("oleaut32.dll");
 if(!dll)ExitProcess(33);
 measure(dll,report);U n=0;
 WriteFile(GetStdHandle(-11),report,sizeof(report),&n,0);
 FreeLibrary(dll);ExitProcess(n==sizeof(report)?0:55);
}
