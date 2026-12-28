/* Freestanding caller. No Engacer headers or exports. */
typedef unsigned U;typedef __UINTPTR_TYPE__ H;typedef unsigned short W;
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

API H GetModuleHandleA(const char*);
API H GetModuleHandleW(const W*);
extern char __ImageBase;
#ifdef _WIN64
#define ROOT "C:\\Program Files\\MhdProbe\\"
#define ROOTW L"C:\\Program Files\\MhdProbe\\"
#else
#define ROOT "C:\\Program Files (x86)\\MhdProbe\\"
#define ROOTW L"C:\\Program Files (x86)\\MhdProbe\\"
#endif
static U out[64+4*32];
static U* volatile anchor=out;
static H result(U slot,H p){
 U *r=out+64+4*slot;
 r[2]=GetLastError();
 r[0]=(U)p;
#ifdef _WIN64
 r[1]=(U)(p>>32);
#endif
 return p;
}
#define CALL(i,fn) (SetLastError(0x731),result(i,fn))
void entry(void){
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1;
 if(fresh)CloseHandle(old);
 H file=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);U n=0;
 if(!ReadFile(file,out+24,128,&n,0)||n!=128||!CloseHandle(file))ExitProcess(57);

 out[2]=fresh;
 result(0,(H)&__ImageBase);
 CALL(1,GetModuleHandleA(0));CALL(2,GetModuleHandleW(0));
 CALL(3,GetModuleHandleA("MhdProbe.EXE"));CALL(4,GetModuleHandleW(ROOTW L"mhdprobe.exe"));
 CALL(5,GetModuleHandleA("marker.dll"));
 CALL(6,GetModuleHandleW(L"Marker"));
 H kernel=CALL(7,GetModuleHandleA("KERNEL32.DLL"));
 CALL(8,GetModuleHandleW(L"kernel32"));
 if(kernel){
    H getter=GetProcAddress(kernel,"GetCurrentProcessId");
    if(getter)out[3]=((U(__stdcall*)(void))getter)();
 }
 H dll=CALL(9,LoadLibraryA("marker.dll"));
 H borrowed=CALL(10,GetModuleHandleW(L"MARKER.DLL"));
 CALL(11,GetModuleHandleA("marker"));
 CALL(12,GetModuleHandleA(ROOT "marker.dll"));
 CALL(13,GetModuleHandleW(ROOTW L"marker.dll"));
 CALL(14,GetModuleHandleW(L"marker"));CALL(15,GetModuleHandleA("MarKeR.DlL"));
 CALL(16,GetModuleHandleA("C:\\Elsewhere\\marker.dll"));
 CALL(17,GetModuleHandleW(L"missing-613.dll"));
 if(borrowed){
   H entry=GetProcAddress(borrowed,"marker36");
   if(entry)out[4]=((U(*)(void))entry)();
 }
 if(dll)out[5]=FreeLibrary(dll);
 CALL(18,GetModuleHandleA("marker.dll"));
 CALL(19,GetModuleHandleW(ROOTW L"marker.dll"));
 CALL(20,GetModuleHandleW(L"KERNEL32.dll"));
 CALL(21,GetModuleHandleA("MISSING-921"));
 CALL(22,GetModuleHandleW(0));
 CALL(23,GetModuleHandleA(ROOT "mhdprobe.exe"));
 file=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(file))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
