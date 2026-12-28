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




API H CreateFileA(const char*,U,U,void*,U,U,H);
typedef U (__stdcall *Set)(const void*);
typedef U (__stdcall *Get)(U,void*);
typedef U (__stdcall *Make)(const void*,void*);
static U out[128+24*64];
static U* volatile anchor=out;
static B input[128];
#define BASE "C:\\Users\\Owner\\Documents"
#define DA BASE "\\cwd-\xc4\xb0\xe6\x96\x87\xf0\x9f\x9a\x80"
#define DW DOC L"cwd-\u0130\u6587\U0001f680"
#define BAD BASE "\\bad-\xed\xa0\x80.dat"
static Get fn[2];
static void capture(U i,U cap){
 U *r=out+128+i*64;
 for(U j=0;j<64;j++)r[j]=0xcccccccc;
 r[0]=cap;r[1]=i%2;
 r[2]=fn[i%2](cap,cap?(void*)(r+4):0);
}
static U write_rel(U wide,const char *a,const W *w,U offset){
 H f=wide?CreateFileW(w,0x40000000,0,0,1,0,0):CreateFileA(a,0x40000000,0,0,1,0,0);
 U n=0;
 return (f!=(H)-1)&&WriteFile(f,input+offset,32,&n,0)&&n==32&&CloseHandle(f);
}
static U read_rel(U wide,const char *a,const W *w,U slot){
 H f=wide?CreateFileW(w,0x80000000,1,0,3,0,0):CreateFileA(a,0x80000000,1,0,3,0,0);
 U n=0;
 return (f!=(H)-1)&&ReadFile(f,out+slot,32,&n,0)&&n==32&&CloseHandle(f);
}
#define CALL(n,expr) do{SetLastError(0x731);out[n]=(expr);out[(n)+1]=GetLastError();}while(0)
void entry(void){
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1;
 if(fresh)CloseHandle(old);
 H file=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);U n=0;
 if(!ReadFile(file,input,sizeof(input),&n,0)||n!=sizeof(input)||!CloseHandle(file))ExitProcess(57);
 H dll=LoadLibraryA("KERNEL32.DLL");out[2]=!!dll;




 Make create=(Make)GetProcAddress(dll,"CreateDirectoryW");
 Set sa=(Set)GetProcAddress(dll,"SetCurrentDirectoryA");
 Set sw=(Set)GetProcAddress(dll,"SetCurrentDirectoryW");
 fn[0]=(Get)GetProcAddress(dll,"GetCurrentDirectoryA");
 fn[1]=(Get)GetProcAddress(dll,"GetCurrentDirectoryW");
 out[3]=(!!create)|((!!sa)<<1)|((!!sw)<<2)|((!!fn[0])<<3)|((!!fn[1])<<4);
 out[5]=fresh;
 SetLastError(0);
 out[6]=!!GetProcAddress(dll,"MissingCwdExport467");
 out[7]=GetLastError();
 if(out[3]!=31)goto done;
 capture(0,104);capture(1,104);
 if(!fresh)out[4]=create(DW,0);
 CALL(8,sw(DW));capture(2,104);capture(3,104);
 capture(4,0);capture(5,0);capture(6,5);capture(7,5);
 U na=out[128+2*64+2],nw=out[128+3*64+2];
 if(na<=100&&nw<=100){capture(8,na);capture(9,nw);capture(10,na+1);capture(11,nw+1);}
 if(!fresh)out[10]=write_rel(0,"first",0,0);
 out[11]=read_rel(1,0,L"first",64);
 CALL(12,sw(L"unavailable"));capture(12,104);capture(13,104);
 CALL(14,sa("first"));capture(14,104);capture(15,104);
 CALL(16,sa(BAD));capture(16,104);capture(17,104);
 CALL(18,sw(L".."));capture(18,104);capture(19,104);
 CALL(20,sa(DA));capture(20,104);capture(21,104);
 if(!fresh)out[22]=write_rel(1,0,L"second",32);
 out[23]=read_rel(0,"second",0,72);
 out[24]=read_rel(1,0,L"..\\challenge.bin",80);
 CALL(26,sw(L"second"));capture(22,104);capture(23,104);
 done:
 out[56]=FreeLibrary(dll);
 file=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(file))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}

