#include "frame.h"
#define API __declspec(dllimport) __stdcall
API void ExitProcess(U);
API H GetStdHandle(int);
API U WriteFile(H,const void*,U,U*,void*);
API H LoadLibraryA(const char*);
API H GetProcAddress(H,const char*);
API U GetLastError(void);
void __cdecl raise_inside(void){}
void entry(void){
 H dll=LoadLibraryA("msvcrt.dll");
 H ptr=GetProcAddress(dll,"_EH_prolog");U n=0;
#ifdef _WIN64
 U r[2]={!!ptr,GetLastError()};
 if(!WriteFile(GetStdHandle(-11),r,sizeof r,&n,0)||n!=sizeof r)ExitProcess(44);
#else
 if(!ptr)ExitProcess(33);
 proc=ptr;
 observe();
 if(!WriteFile(GetStdHandle(-11),(void*)snap,sizeof snap,&n,0)||n!=sizeof snap)ExitProcess(44);
#endif
 ExitProcess(0);
}
