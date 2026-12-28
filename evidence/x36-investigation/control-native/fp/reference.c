#include "round.h"
#define API __declspec(dllimport) __stdcall
API void ExitProcess(U);
API H GetStdHandle(int);
API U WriteFile(H,const void*,U,U*,void*);
API H LoadLibraryA(const char*);
API H GetProcAddress(H,const char*);
void entry(void){
 H dll=LoadLibraryA("msvcrt.dll");
 Control c=(Control)GetProcAddress(dll,"_controlfp");if(!c)ExitProcess(33);
 U r[80],n=0;run(r,c);
 if(!WriteFile(GetStdHandle(-11),r,sizeof r,&n,0)||n!=sizeof r)ExitProcess(44);
 ExitProcess(0);
}
