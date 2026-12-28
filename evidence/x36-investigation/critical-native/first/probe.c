/* Ordinary freestanding Windows binaries, same source and challenge on both ABIs. */
typedef unsigned U;
typedef __UINTPTR_TYPE__ H;
typedef unsigned short W;
#define API __declspec(dllimport) __stdcall
#define DOC L"C:\\Users\\Owner\\Documents\\"
typedef struct {H debug;U lock,depth;H owner,sem,spin;} CS;
_Static_assert(sizeof(CS)==(sizeof(H)==4?24:40),"Windows ABI");
API void ExitProcess(U);
API U GetCurrentProcessId(void);
API U GetCurrentThreadId(void);
API U WriteFile(H,const void*,U,U*,void*);
API U ReadFile(H,void*,U,U*,void*);
API H CreateFileW(const W*,U,U,void*,U,U,H);
API U CloseHandle(H);
API H GetStdHandle(int);
API U GetTickCount(void);
API U GetLastError(void);
API void SetLastError(U);
API H LoadLibraryA(const char*);
API H GetProcAddress(H,const char*);
API U FreeLibrary(H);
API H CreateThread(void*,H,U(__stdcall*)(void*),void*,U,U*);
API U GetExitCodeThread(H,U*);
API U WaitForSingleObject(H,U);
API H CreateEventW(void*,U,U,const W*);
API U SetEvent(H);
API void InitializeCriticalSection(CS*);
API U InitializeCriticalSectionAndSpinCount(CS*,U);
API U InitializeCriticalSectionEx(CS*,U,U);
API void EnterCriticalSection(CS*);
API U TryEnterCriticalSection(CS*);
API void LeaveCriticalSection(CS*);
API void DeleteCriticalSection(CS*);
typedef void (__stdcall *VoidFn)(CS*);
typedef U (__stdcall *TryFn)(CS*);
typedef U (__stdcall *SpinFn)(CS*,U);
typedef U (__stdcall *ExFn)(CS*,U,U);
static struct {H left;CS section;H right;} box;
static CS * volatile cs=&box.section;
static volatile U word;
static H event,api[7];
static U seeds[8];
static U out[12+8*40];
static void print(const char *text,U length){
 U written;
 WriteFile(GetStdHandle(-11),text,length,&written,0);
}
static U __stdcall competitor(void *opaque){
 volatile U *r=opaque;
 U dyn=r[0]&1;
 r[6]=GetCurrentThreadId();
 r[7]=dyn?((TryFn)api[4])(cs):TryEnterCriticalSection(cs);
 r[8]=(U)cs->owner;r[9]=cs->depth;
 if(r[7]){if(dyn)((VoidFn)api[5])(cs);else LeaveCriticalSection(cs);}
 r[10]=1;
 if(!SetEvent(event))return 0xeeee;
 if(dyn)((VoidFn)api[3])(cs);else EnterCriticalSection(cs);
 r[23]=r[10];
 r[24]=(U)cs->owner;r[25]=cs->depth;r[26]=word;
 word=(word+0x64086u)^seeds[r[0]];
 r[10]=4;
 if(dyn)((VoidFn)api[5])(cs);else LeaveCriticalSection(cs);
 return 0x800+(seeds[r[0]]&0x3ff);
}
static void run(U i){
 volatile U *r=out+12+40*i;
 U dyn=i&1,spin=(seeds[i]&127)+1;
 r[0]=i;
 box.left=0x19ab4407u;box.right=0xb83a7891u;
 switch(i%3){
  case 0:if(dyn)((VoidFn)api[0])(cs);else InitializeCriticalSection(cs);r[1]=2;break;
  case 1:r[1]=dyn?((SpinFn)api[1])(cs,spin):InitializeCriticalSectionAndSpinCount(cs,spin);break;
  default:r[1]=dyn?((ExFn)api[2])(cs,spin,0):InitializeCriticalSectionEx(cs,spin,0);
 }
 r[2]=cs->depth;r[3]=(U)cs->spin;
 if(dyn)((VoidFn)api[3])(cs);else EnterCriticalSection(cs);
 r[4]=dyn?((TryFn)api[4])(cs):TryEnterCriticalSection(cs);
 word=seeds[i];
 event=CreateEventW(0,1,0,0);
 U id=0;
 H t=CreateThread(0,0,competitor,(void*)r,0,&id);
 r[5]=id;
 r[11]=WaitForSingleObject(event,4000);
 U code=0;
 if(r[11])ExitProcess(61);
 if(!i)print("contending\n",11);
 U tick=GetTickCount();
 r[12]=WaitForSingleObject(t,120);
 r[13]=GetTickCount()-tick;
 r[14]=GetExitCodeThread(t,&code);r[15]=code;
 r[16]=(U)cs->owner;r[17]=cs->depth;r[18]=r[10];
 r[10]=2;
 if(dyn)((VoidFn)api[5])(cs);else LeaveCriticalSection(cs);
 r[19]=WaitForSingleObject(t,120);
 r[20]=(U)cs->owner;r[21]=cs->depth;r[22]=r[10];
 r[35]=GetExitCodeThread(t,&code);r[36]=code;
 word=seeds[i]^0xa193c2d7u;r[10]=3;
 if(dyn)((VoidFn)api[5])(cs);else LeaveCriticalSection(cs);
 r[27]=WaitForSingleObject(t,5000);
 r[28]=GetExitCodeThread(t,&code);r[29]=code;
 r[30]=word;r[31]=(U)cs->owner;r[32]=cs->depth;
 if(r[27])ExitProcess(63);
 r[37]=CloseHandle(t);r[38]=CloseHandle(event);
 if(dyn)((VoidFn)api[6])(cs);else DeleteCriticalSection(cs);
 r[33]=(U)box.left;r[34]=(U)box.right;
 r[39]=(box.left==0x19ab4407u&&box.right==0xb83a7891u);
}
static const char*names[]={"InitializeCriticalSection","InitializeCriticalSectionAndSpinCount","InitializeCriticalSectionEx","EnterCriticalSection","TryEnterCriticalSection","LeaveCriticalSection","DeleteCriticalSection"};
void entry(void){
 out[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();out[2]=GetCurrentThreadId();out[3]=sizeof(CS);
 H lib=LoadLibraryA("KERNEL32.DLL");
 if(!lib)ExitProcess(41);
 for(U i=0;i<7;i++){api[i]=GetProcAddress(lib,names[i]);if(!api[i])ExitProcess(42+i);out[4]|=1u<<i;}
 SetLastError(0);
 out[5]=!!GetProcAddress(lib,"CriticalSectionDoesNotExist_3931");out[6]=GetLastError();
 SetLastError(0);
 out[7]=InitializeCriticalSectionEx(cs,1,1);out[8]=GetLastError();
 if(out[7])DeleteCriticalSection(cs);
 U got=0;
 H h=CreateFileW(DOC L"challenge.bin",0x80000000u,1,0,3,0,0);
 if(!ReadFile(h,seeds,sizeof(seeds),&got,0)||got!=sizeof(seeds)||!CloseHandle(h))ExitProcess(58);
 for(U i=0;i<8;i++){run(i);out[9]++;}
 out[10]=FreeLibrary(lib);out[11]=sizeof(out);
 h=CreateFileW(DOC L"report.bin",0x40000000u,0,0,1,0,0);
 if(!WriteFile(h,out,sizeof(out),&got,0)||got!=sizeof(out)||!CloseHandle(h))ExitProcess(59);
 print("finished\n",9);
 ExitProcess(0);
}
