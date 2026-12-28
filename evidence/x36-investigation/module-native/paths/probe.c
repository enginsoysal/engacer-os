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
API U GetModuleFileNameW(H,W*,U);
API U GetModuleFileNameA(H,char*,U);
extern char __ImageBase;
static U out[64+24*64];
static U* volatile anchor=out;
static void capture(H module,U cap,U wide,U slot){
 U *r=out+64+64*slot;
 for(U i=0;i<64;i++)r[i]=0xcccccccc;
 r[0]=(U)module;r[1]=cap;r[2]=wide;
 SetLastError(0x731);
 r[3]=wide?GetModuleFileNameW(module,(W*)(r+6),cap):GetModuleFileNameA(module,(char*)(r+6),cap);
 r[4]=GetLastError();
}
void entry(void){
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1;
 if(fresh)CloseHandle(old);
 H file=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);U n=0;
 if(!ReadFile(file,out+24,128,&n,0)||n!=128||!CloseHandle(file))ExitProcess(57);
 H dll=LoadLibraryA("marker.dll");out[2]=(U)dll;
 H addr=GetProcAddress(dll,"marker36");
 if(addr)out[3]=((U(*)(void))addr)();
 H exe=(H)&__ImageBase;out[4]=(U)exe;out[5]=fresh;
 for(U i=0;i<2;++i){
 U s=i*12;
 capture(0,104,i,s);
 U len=out[64+64*s+3];
 if(!len||len>100)len=50;
 capture(exe,104,i,s+1);
 capture(dll,104,i,s+2);
 capture((H)0x9911,104,i,s+3);
 capture(0,0,i,s+4);
 capture(0,1,i,s+5);
 capture(0,7,i,s+6);
 capture(0,len,i,s+7);
 capture(0,len+1,i,s+8);
 capture(dll,6,i,s+9);
 capture(dll+1,104,i,s+10);
 }
 out[6]=FreeLibrary(dll);
 for(U i=0;i<2;++i)capture(dll,104,i,i*12+11);
 file=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(file))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
