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
API H CreateThread(void*,H,U(__stdcall*)(void*),void*,U,U*);
API U WaitForSingleObject(H,U);
API U GetCurrentThreadId(void);
typedef void (__cdecl *NoArg)(void);
typedef void (__cdecl *Status)(int);
static U out[48];
static U* volatile anchor=out;
static NoArg t,a;
static Status x;
static const W *paths[]={DOC L"report.bin",DOC L"restart.bin",DOC L"third.bin",DOC L"fourth.bin",DOC L"returned.bin"};
static void save(U i){
 U n=0;H file=CreateFileW(paths[i],0x40000000,0,0,1,0,0);
 if(!WriteFile(file,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(file))ExitProcess(83);
}
static U __stdcall call(void* p){
 U i=(U)(H)p;
 out[8]=GetCurrentThreadId();
 save(i);
 if(i==0||i==3)t();else if(i==1)a();else x((int)out[9]);
 save(4);ExitProcess(84);return 85;
}
void entry(void){
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();
 U i=0;
 for(;i<4;i++){H f=CreateFileW(paths[i],0x80000000,1,0,3,0,0);if(f==(H)-1)break;CloseHandle(f);}
 if(i==4)ExitProcess(86);
 H file=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);U n=0;
 if(!ReadFile(file,out+16,128,&n,0)||n!=128||!CloseHandle(file))ExitProcess(57);
 H dll=LoadLibraryA("msvcrt.dll");out[2]=!!dll;
 t=(NoArg)GetProcAddress(dll,"?terminate@@YAXXZ");a=(NoArg)GetProcAddress(dll,"abort");x=(Status)GetProcAddress(dll,"_exit");
 out[3]=!!t&&!!a&&!!x;out[4]=GetCurrentThreadId();out[5]=i;
 SetLastError(0);out[6]=!!GetProcAddress(dll,"?terminate@@xxxx");out[7]=GetLastError();
 if(!out[3])ExitProcess(82);
 out[9]=i==2?100+out[16]%140:3;
 out[10]=(U)(H)(i==0||i==3?t:i==1?a:(NoArg)x);
 if(i<2)call((void*)(H)i);
 H thread=CreateThread(0,0,call,(void*)(H)i,0,0);
 if(!thread)ExitProcess(81);
 WaitForSingleObject(thread,5000);
 save(4);ExitProcess(80);
}
