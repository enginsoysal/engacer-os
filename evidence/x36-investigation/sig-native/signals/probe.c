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
typedef struct {U code,flags;H nested,address;U count;H arg[15];} Record;
typedef struct {Record *record;void *context;} Packet;
typedef int (__stdcall *Callback)(Packet*);
typedef Callback (__stdcall *Install)(Callback);
typedef void (__stdcall *Raise)(U,U,U,H*);
static U out[160];
static U* volatile anchor=out;
static B input[128];

API H CreateThread(void*,H,U(__stdcall*)(void*),void*,U,U*);
API U WaitForSingleObject(H,U);
API U GetCurrentThreadId(void);
typedef H (__cdecl *Signal)(int,H);
typedef int (__cdecl *XFilter)(U,Packet*);
static Signal signal;
static XFilter xf;
static volatile U step;
static void __cdecl handler(int sig){
 U *d=out+64+step*8;
 d[4]++;d[5]=(U)sig;d[6]=!signal(sig,0);
}
static void __cdecl fp(int sig,int sub){handler(sig);out[64+step*8+7]=sub;}
static int __stdcall top(Packet*p){
 if(!p||!p->record||!p->context||step>=8)ExitProcess(74);
 U *d=out+64+step*8;
 d[0]++;d[1]=p->record->code;d[2]=p->record->count==1&&p->record->arg[0]==input[step];
 d[3]=(U)xf(d[1],p);
 return -1;
}
static U __stdcall worker(void *p){
 out[50]=GetCurrentThreadId();
 out[51]=(U)signal(11,1);
 out[52]=(U)signal(11,1);
 return 0;
}
void entry(void){
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1;
 if(fresh)CloseHandle(old);
 H file=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);U n=0;
 if(!ReadFile(file,input,sizeof(input),&n,0)||n!=sizeof(input)||!CloseHandle(file))ExitProcess(57);
 H dll=LoadLibraryA("msvcrt.dll");out[2]=!!dll;










 H k=LoadLibraryA("KERNEL32.DLL");
 Raise raise=(Raise)GetProcAddress(k,"RaiseException");
 Install install=(Install)GetProcAddress(k,"SetUnhandledExceptionFilter");
 xf=(XFilter)GetProcAddress(dll,"_XcptFilter");signal=(Signal)GetProcAddress(dll,"signal");
 out[3]=!!xf&&!!signal&&!!raise&&!!install;out[5]=fresh;
 SetLastError(0);out[6]=!!GetProcAddress(dll,"nosignal123");out[7]=GetLastError();
 if(!out[3])goto done;
 for(U i=0;i<128;i++)((B*)(out+16))[i]=input[i];
 out[8]=!install(top);
 out[9]=signal(99,0)==(H)-1;
 out[49]=GetCurrentThreadId();
 static U codes[]={0xe142beef,0xc0000005,0xc000001d,0xc000001d,0xc000008e,0xc0000005,0xc0000005,0xc0000092};
 for(step=0;step<8;step++){
    if(step==2)out[10]=(U)signal(4,1);
    if(step==3)out[11]=(U)signal(4,(H)handler);
    if(step==4)out[12]=(U)signal(8,(H)fp);
    if(step==7)out[55]=(U)signal(8,(H)fp);
    if(step==5){
      out[13]=(U)signal(11,(H)handler);
      H h=CreateThread(0,0,worker,0,0,0);if(!h)ExitProcess(66);
      out[53]=WaitForSingleObject(h,5000);out[54]=CloseHandle(h);
    }
    H param=input[step];
    raise(codes[step],0,1,&param);
    out[14]++;
 }
 out[15]=install(0)==top;
 FreeLibrary(k);
 done:
 out[56]=FreeLibrary(dll);
 file=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(file))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
