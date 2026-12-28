typedef unsigned U;typedef __UINTPTR_TYPE__ H;
#define API __declspec(dllimport) __stdcall
API void ExitProcess(U);
API U SetErrorMode(U);
API H GetStdHandle(int);
API U WriteFile(H,const void*,U,U*,void*);
API H LoadLibraryA(const char*);
API H GetProcAddress(H,const char*);
typedef int (__cdecl *Mode)(int);
typedef void (__cdecl *Set)(int);
typedef int (__cdecl *Pure)(void);
typedef int (__stdcall *Callback)(void**);
API Callback SetUnhandledExceptionFilter(Callback);
int __stdcall observe(void**p){
 U *r=(U*)p[0],n=0;
 WriteFile(GetStdHandle(-11),r,8,&n,0);
 return 0;
}
void entry(void){
 SetUnhandledExceptionFilter(observe);

 SetErrorMode(2);
 H dll=LoadLibraryA("msvcrt.dll");
 Mode mode=(Mode)GetProcAddress(dll,"_set_error_mode");
 Set set=(Set)GetProcAddress(dll,"__set_app_type");
 Pure pure=(Pure)GetProcAddress(dll,"_purecall");
 if(!mode||!set||!pure)ExitProcess(74);
 set(1);mode(1);
 U out[3]={!!pure,!!GetProcAddress(dll,"_get_purecall_handler"),!!GetProcAddress(dll,"_set_purecall_handler")},n=0;
 if(!WriteFile(GetStdHandle(-11),out,sizeof out,&n,0)||n!=sizeof out)ExitProcess(43);
 pure();
 ExitProcess(72);
}
