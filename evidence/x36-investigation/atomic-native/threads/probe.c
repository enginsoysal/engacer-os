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
typedef U (__stdcall *One)(volatile U*);
typedef U (__stdcall *Two)(volatile U*,U);
typedef U (__stdcall *Three)(volatile U*,U,U);
API H CreateThread(void*,H,U(__stdcall*)(void*),void*,U,U*);
API U GetCurrentThreadId(void);
API U GetExitCodeThread(H,U*);
API U WaitForSingleObject(H,U);
API void Sleep(U);
static U out[1024];
static U* volatile anchor=out;
static B input[128];
static volatile U guarded[3],go;
static Two add;
static U __stdcall worker(void *arg){
 U k=(U)(H)arg;
 out[64+k]=GetCurrentThreadId();
 U *r=out+512+256*k;
 while(!go)Sleep(0);
 for(U i=0;i<256;i++){
   r[i]=add(guarded+1,1);
   if(i%8==7)Sleep(0);
 }
 return 27+k;
}
void entry(void){
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1;
 if(fresh)CloseHandle(old);
 H file=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);U n=0;
 if(!ReadFile(file,input,sizeof(input),&n,0)||n!=sizeof(input)||!CloseHandle(file))ExitProcess(57);
 H dll=LoadLibraryA("KERNEL32.DLL");out[2]=!!dll;









 One inc=(One)GetProcAddress(dll,"InterlockedIncrement");
 One dec=(One)GetProcAddress(dll,"InterlockedDecrement");
 Two swap=(Two)GetProcAddress(dll,"InterlockedExchange");
 add=(Two)GetProcAddress(dll,"InterlockedExchangeAdd");
 Three cas=(Three)GetProcAddress(dll,"InterlockedCompareExchange");
 out[3]=!!inc&&!!dec&&!!swap&&!!add&&!!cas;out[5]=fresh;
 SetLastError(0);out[6]=!!GetProcAddress(dll,"MissingAtomic296");out[7]=GetLastError();
 if(!out[3])goto done;
 for(U i=0;i<128;i++)((B*)(out+16))[i]=input[i];
 guarded[0]=out[16];guarded[2]=out[47];volatile U *p=guarded+1;
 *p=0x7fffffffu;
 out[8]=inc(p);out[9]=*p;out[10]=dec(p);out[11]=*p;
 *p=0xffffffffu;
 out[12]=add(p,1);out[13]=*p;out[14]=dec(p);out[15]=*p;
 for(U i=0;i<32;i++){
   U *r=out+128+i*12;
   U a=out[16+i]^fresh,b=out[16+((i+1)&31)],v=b^0x5ca3737bu;
   *p=a;
   r[0]=swap(p,b);r[1]=*p;
   r[2]=cas(p,v,b+1);r[3]=*p;
   r[4]=cas(p,v,b);r[5]=*p;
   r[6]=add(p,a);r[7]=*p;
   r[8]=inc(p);r[9]=*p;
   r[10]=dec(p);r[11]=*p;
 }
 *p=0;
 H first=CreateThread(0,0,worker,0,0,out+66);
 H second=CreateThread(0,0,worker,(void*)1,0,out+67);
 out[68]=!!first&&!!second&&first!=second;
 go=1;
 out[69]=WaitForSingleObject(first,10000);
 out[70]=WaitForSingleObject(second,10000);
 out[71]=GetExitCodeThread(first,out+72);
 out[73]=GetExitCodeThread(second,out+74);
 out[75]=CloseHandle(first)&&CloseHandle(second);
 out[76]=*p;out[77]=guarded[0];out[78]=guarded[2];
 done:
 out[56]=FreeLibrary(dll);
 file=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(file))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}


