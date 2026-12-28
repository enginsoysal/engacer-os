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


typedef U (__stdcall *Get)(const void*);
typedef U (__stdcall *Set)(const void*,U);
static U out[128];
static U* volatile anchor=out;
static B input[128];
#define BASE "C:\\Users\\Owner\\Documents\\"
static const char nameA[]=BASE "attrs-\xc4\xb0\xe6\x96\x87\xf0\x9f\x9a\x80.dat";
static const W nameW[]=DOC L"attrs-\u0130\u6587\U0001f680.dat";
static const char badA[]=BASE "bad-\xed\xa0\x80.dat";
static const char absentA[]=BASE "absent-85246.dat";
static const W absentW[]=DOC L"absent-85246.dat";
#define CALL(n,expr) do{SetLastError(0x731);out[n]=(expr);out[(n)+1]=GetLastError();}while(0)
void entry(void){
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1;
 if(fresh)CloseHandle(old);
 H file=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);U n=0;
 if(!ReadFile(file,input,sizeof(input),&n,0)||n!=sizeof(input)||!CloseHandle(file))ExitProcess(57);
 H dll=LoadLibraryA("KERNEL32.DLL");out[2]=!!dll;


 Get ga=(Get)GetProcAddress(dll,"GetFileAttributesA");
 Get gw=(Get)GetProcAddress(dll,"GetFileAttributesW");
 Set sa=(Set)GetProcAddress(dll,"SetFileAttributesA");
 Set sw=(Set)GetProcAddress(dll,"SetFileAttributesW");
 out[3]=(!!ga)|((!!gw)<<1)|((!!sa)<<2)|((!!sw)<<3);out[5]=fresh;
 SetLastError(0);
 out[6]=!!GetProcAddress(dll,"MissingAttributesExport467");
 out[7]=GetLastError();
 if(!ga||!gw||!sa||!sw)goto done;
 if(!fresh){
   H f=CreateFileW(nameW,0x40000000,0,0,1,0,0);
   out[4]=(f!=(H)-1)&&WriteFile(f,input,sizeof(input),&n,0)&&n==sizeof(input)&&CloseHandle(f);
 }else out[4]=2;
 CALL(8,ga(nameA)); CALL(10,gw(nameW));
 CALL(12,sa(nameA,0x22)); CALL(14,gw(nameW));
 CALL(16,sw(nameW,0x24)); CALL(18,ga(nameA));
 CALL(20,sa(nameA,0x4000)); CALL(22,gw(nameW));
 CALL(24,sw(nameW,0x4000)); CALL(26,ga(nameA));
 CALL(28,sa(badA,0x80)); CALL(30,ga(badA));
 CALL(32,sa(absentA,0x80)); CALL(34,ga(absentA));
 CALL(36,sw(absentW,0x80)); CALL(38,gw(absentW));
 CALL(40,sa(nameA,fresh?0x80:0x26));CALL(42,gw(nameW));
 H f=CreateFileW(nameW,0x80000000,1,0,3,0,0);
 out[44]=(f!=(H)-1)&&ReadFile(f,out+64,sizeof input,&n,0)&&n==sizeof input&&CloseHandle(f);
 done:
 out[45]=FreeLibrary(dll);
 file=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(file))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}

