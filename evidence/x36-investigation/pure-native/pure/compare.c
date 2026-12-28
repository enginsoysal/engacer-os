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
 U event[3]={2,r[0],r[1]};WriteFile(GetStdHandle(-11),event,sizeof event,&n,0);
 return 0;
}
API H AddVectoredExceptionHandler(U,Callback);
int __stdcall first(void**p){
 U *r=(U*)p[0],n=0;
 U msg[3]={1,r[0],r[1]};
 WriteFile(GetStdHandle(-11),msg,sizeof msg,&n,0);
 return 0;
}
API void RaiseException(U,U,U,H*);
void entry(void){

 if(!AddVectoredExceptionHandler(1,first))ExitProcess(47);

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
 RaiseException(0xc0000002,1,0,0);
 ExitProcess(72);
}
