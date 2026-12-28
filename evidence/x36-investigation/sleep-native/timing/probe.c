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
typedef volatile B *P;







typedef H (__stdcall *Process)(void);
typedef U (__stdcall *Mask)(H,H*,H*);
API H CreateThread(void*,H,U(__stdcall*)(void*),void*,U,U*);
API U GetCurrentThreadId(void);
API U GetExitCodeThread(H,U*);
API U WaitForSingleObject(H,U);

typedef U (__stdcall *Wait)(U,H*,U,U);
API H CreateEventW(void*,U,U,const W*);
API U SetEvent(H);
API U ResetEvent(H);
API U GetTickCount(void);
static U out[160];
static U* volatile anchor=out;
static B input[128];
typedef void (__stdcall *SleepFn)(U);
static SleepFn pause;
static volatile U request,reply;
static U __stdcall worker(void *unused){
 out[72]=GetCurrentThreadId();
 out[73]=SetEvent((H)unused);
 U started=GetTickCount();
 while(!request){if(GetTickCount()-started>3000)return 13;pause(0);}
 reply=1;
 out[74]=GetTickCount();
 pause(600);
 out[75]=GetTickCount();
 reply=2;
 return 207;
}
void entry(void){
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1;
 if(fresh)CloseHandle(old);
 H file=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);U n=0;
 if(!ReadFile(file,input,sizeof(input),&n,0)||n!=sizeof(input)||!CloseHandle(file))ExitProcess(57);
 H dll=LoadLibraryA("KERNEL32.DLL");out[2]=!!dll;









 pause=(SleepFn)GetProcAddress(dll,"Sleep");
 out[3]=!!pause;out[5]=fresh;
 SetLastError(0);out[6]=!!GetProcAddress(dll,"MissingSleep296");out[7]=GetLastError();
 if(!pause)goto done;
 for(U i=0;i<128;i++)((B*)(out+16))[i]=input[i];
 out[8]=GetCurrentThreadId();
 H ready=CreateEventW(0,0,0,0);out[9]=!!ready;
 H thread=CreateThread(0,0,worker,(void*)ready,0,out+64);out[65]=!!thread;
 out[66]=WaitForSingleObject(ready,5000);
 out[67]=GetTickCount();out[68]=reply;
 request=1;pause(0);out[69]=reply;out[70]=GetTickCount();
 out[71]=1200+input[fresh];
 out[76]=GetTickCount();pause(out[71]);out[77]=GetTickCount();
 out[78]=reply;
 out[79]=WaitForSingleObject(thread,0);
 out[80]=GetExitCodeThread(thread,out+81);
 out[82]=CloseHandle(thread)&&CloseHandle(ready);
 done:
 out[56]=FreeLibrary(dll);
 file=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(file))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}


