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
static H a,b,gate,stall;
static U __stdcall worker(void *unused){
 out[72]=GetCurrentThreadId();
 out[73]=WaitForSingleObject(gate,5000);
 out[74]=WaitForSingleObject(stall,600);
 out[75]=GetTickCount();out[76]=SetEvent(b);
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









 Wait wait=(Wait)GetProcAddress(dll,"WaitForMultipleObjects");
 out[3]=!!wait;out[5]=fresh;
 SetLastError(0);out[6]=!!GetProcAddress(dll,"MissingWait296");out[7]=GetLastError();
 if(!wait)goto done;
 for(U i=0;i<128;i++)((B*)(out+16))[i]=input[i];
 out[8]=GetCurrentThreadId();
 a=CreateEventW(0,0,0,0);b=CreateEventW(0,0,0,0);
 gate=CreateEventW(0,0,0,0);stall=CreateEventW(0,0,0,0);
 out[9]=!!a&&!!b&&a!=b&&!!gate&&!!stall;
 H handles[2]={a,b};
 out[64]=wait(2,handles,0,0);
 out[65]=SetEvent(a);
 out[66]=wait(2,handles,1,0);
 out[67]=wait(2,handles,0,0);
 out[68]=wait(2,handles,0,0);
 out[69]=SetEvent(b)&&SetEvent(a);
 out[70]=wait(2,handles,0,0);
 out[71]=wait(2,handles,0,0);
 out[77]=SetEvent(b)&&SetEvent(a);
 out[78]=wait(2,handles,1,0);
 out[79]=wait(2,handles,0,0);
 U t=GetTickCount();out[80]=wait(2,handles,0,45);out[81]=GetTickCount()-t;
 H thread=CreateThread(0,0,worker,0,0,out+82);out[83]=!!thread;
 out[84]=GetTickCount();out[85]=SetEvent(gate);
 out[86]=wait(2,handles,0,5000);out[87]=GetTickCount();
 H pair[2]={thread,a};
 out[88]=SetEvent(a);out[89]=wait(2,pair,1,5000);
 out[90]=GetExitCodeThread(thread,out+91);out[92]=wait(2,pair,0,0);
 out[93]=wait(2,handles,0,0);
 SetLastError(0);out[94]=wait(0,handles,0,0);out[95]=GetLastError();
 out[96]=CloseHandle(thread);
 SetLastError(0);out[97]=wait(2,pair,0,0);out[98]=GetLastError();
 out[99]=SetEvent(a);out[100]=CloseHandle(b);
 SetLastError(0);out[101]=wait(2,handles,0,0);out[102]=GetLastError();
 out[103]=WaitForSingleObject(a,0);
 out[104]=CloseHandle(a)&&CloseHandle(gate)&&CloseHandle(stall);
 done:
 out[56]=FreeLibrary(dll);
 file=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(file))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}


