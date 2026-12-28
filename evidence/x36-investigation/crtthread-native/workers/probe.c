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
typedef U (__stdcall *Callback)(void *);
typedef H (__cdecl *Begin)(void*,U,Callback,void*,U,U*);
typedef void (__cdecl *End)(U);
API U GetCurrentThreadId(void);
API U GetExitCodeThread(H,U*);
API U WaitForSingleObject(H,U);
API H CreateEventW(void*,U,U,const W*);
API U SetEvent(H);
API void Sleep(U);
static U out[160];
static U* volatile anchor=out;
static B input[128];
static volatile U wrong[3];
static H gate;
static End finish;
static U __stdcall worker(void *arg){
 U k=arg==input?0:arg==input+32?1:2;
 if(k==2){for(U i=0;i<3;i++)if(arg==(void*)(wrong+i))wrong[i]++;return 13;}
 U* r=out+64+24*k;
 r[0]=GetCurrentThreadId();
 r[1]=WaitForSingleObject(gate,5000);
 U total=0;
 for(U i=0;i<32;i++)total=total*31+((B*)arg)[i];
 r[2]=total;
 U code=total|0x80000000u;
 if(k){finish(code);r[3]=1;}
 return code;
}
void entry(void){
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1;
 if(fresh)CloseHandle(old);
 H file=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);U n=0;
 if(!ReadFile(file,input,sizeof(input),&n,0)||n!=sizeof(input)||!CloseHandle(file))ExitProcess(57);
 H dll=LoadLibraryA("msvcrt.dll");out[2]=!!dll;









 Begin begin=(Begin)GetProcAddress(dll,"_beginthreadex");
 finish=(End)GetProcAddress(dll,"_endthreadex");
 out[3]=!!begin&&!!finish;out[5]=fresh;
 SetLastError(0);out[6]=!!GetProcAddress(dll,"_missingthread296");out[7]=GetLastError();
 if(!out[3])goto done;
 for(U i=0;i<128;i++){((B*)(out+16))[i]=input[i];input[i]^=fresh;}
 out[8]=GetCurrentThreadId();
 gate=CreateEventW(0,1,0,0);out[9]=!!gate;
 U security[6]={0};
 for(U i=0;i<3;i++){
   U id=0x13572468;
   SetLastError(0);
   out[48+i*2]=!!begin(i==0?security:0,0,worker,(void*)(wrong+i),i==1?128:0,i==2?(U*)1:&id);
   out[49+i*2]=GetLastError();
 }
 H handles[2];
 for(U i=0;i<2;i++){
   U *r=out+64+24*i;
   handles[i]=begin(0,0,worker,input+32*i,0,r+4);
   r[5]=!!handles[i];
   r[6]=WaitForSingleObject(handles[i],0);
   r[7]=GetExitCodeThread(handles[i],r+8);
 }
 out[10]=handles[0]!=handles[1];out[11]=SetEvent(gate);
 for(U i=0;i<2;i++){
   U *r=out+64+24*i;
   r[9]=WaitForSingleObject(handles[i],5000);
   r[10]=GetExitCodeThread(handles[i],r+11);
   r[12]=CloseHandle(handles[i]);
   SetLastError(0);r[13]=WaitForSingleObject(handles[i],0);r[14]=GetLastError();
 }
 out[12]=CloseHandle(gate);Sleep(40);
 for(U i=0;i<3;i++)out[13+i]=wrong[i];
 done:
 out[56]=FreeLibrary(dll);
 file=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(file))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}


