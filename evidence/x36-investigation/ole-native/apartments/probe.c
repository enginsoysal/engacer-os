/* Independent COM/OLE lifetime exercise, no COM object activation. */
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
API H LoadLibraryA(const char*);
API H GetProcAddress(H,const char*);
API U GetCurrentThreadId(void);
API H CreateThread(void*,H,U (__stdcall *)(void*),void*,U,U*);
API U GetExitCodeThread(H,U*);
API U WaitForSingleObject(H,U);
API H CreateEventW(void*,U,U,const W*);
API U SetEvent(H);
typedef U (__stdcall *Init)(void*);
typedef U (__stdcall *InitEx)(void*,U);
typedef void (__stdcall *Uninit)(void);
static Init ole,co;
static InitEx ex;
static Uninit oleEnd,coEnd;
static H ready,gate;
static U out[32+18*16];
static U* volatile anchor=out;
static unsigned char seed[128];
static U __stdcall worker(void *arg){
 U i=(U)((unsigned char*)arg-seed),*r=out+32+16*i;
 r[0]=GetCurrentThreadId();
 r[1]=i%2?ole(0):ex(0,0);
 r[2]=i%2?co(0):ex(0,0);
 r[3]=i%2?ex(0,0):ole(0);
 if(!i){r[4]=SetEvent(ready);r[5]=WaitForSingleObject(gate,20000);}
 coEnd();
 r[6]=i%2?ex(0,0):co(0);
 if(i%2)oleEnd();else coEnd();
 r[7]=i%2?ex(0,0):ole(0);
 /* Deliberately leave only the first worker initialized at exit. */
 if(i){if(i%2)coEnd();else oleEnd();}
 return 0x41000000|(i<<8)|seed[i+out[2]*32];
}
void entry(void){
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1,n=0;
 if(fresh)CloseHandle(old);
 H f=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);
 if(!ReadFile(f,seed,128,&n,0)||n!=128||!CloseHandle(f))ExitProcess(81);
 H dll=LoadLibraryA("ole32.dll");
 ole=(Init)GetProcAddress(dll,"OleInitialize");co=(Init)GetProcAddress(dll,"CoInitialize");
 ex=(InitEx)GetProcAddress(dll,"CoInitializeEx");oleEnd=(Uninit)GetProcAddress(dll,"OleUninitialize");coEnd=(Uninit)GetProcAddress(dll,"CoUninitialize");
 if(!ole||!co||!ex||!oleEnd||!coEnd)ExitProcess(82);
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();out[2]=fresh;
 out[3]=GetProcAddress(dll,"OleDefinitelyAbsent")==0;out[4]=GetLastError();out[5]=GetCurrentThreadId();
 out[6]=ole(seed);out[7]=co(seed);out[8]=ex(seed,2);out[9]=ex(0,16);
 out[10]=ole(0);out[11]=ole(0);out[12]=co(0);out[13]=ex(0,6);out[14]=ex(0,0);
 coEnd();coEnd();oleEnd();out[15]=ex(0,0);
 ready=CreateEventW(0,1,0,0);gate=CreateEventW(0,1,0,0);out[16]=ready&&gate;
 for(U i=0;i<18;i++){
  U *r=out+32+i*16;
  H th=CreateThread(0,0,worker,seed+i,0,r+8);
  r[9]=!!th;if(!th){r[10]=GetLastError();break;}
  if(!i){
   out[17]=WaitForSingleObject(ready,20000);out[18]=WaitForSingleObject(th,0);
   out[19]=ex(0,0);out[20]=co(0);coEnd();out[21]=SetEvent(gate);
  }
  r[11]=WaitForSingleObject(th,20000);r[12]=GetExitCodeThread(th,r+13);r[14]=CloseHandle(th);
  if(r[11])break;
 }
 out[22]=CloseHandle(gate);out[23]=CloseHandle(ready);
 out[24]=ex(0,0);oleEnd();
 out[25]=ex(0,0);out[26]=ole(0);out[27]=ex(0,0);coEnd();out[28]=ex(0,2);coEnd();
 out[29]=ex(0,6);out[30]=ole(0);oleEnd();coEnd();out[31]=ex(0,0);coEnd();
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
