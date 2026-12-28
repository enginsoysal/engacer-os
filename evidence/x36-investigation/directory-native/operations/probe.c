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



typedef U (__stdcall *One)(const void*);
typedef U (__stdcall *Two)(const void*,const void*);
typedef U (__stdcall *Three)(const void*,const void*,U);
static U out[256];
static U* volatile anchor=out;
static B input[128];
#define BASE "C:\\Users\\Owner\\Documents\\"
#define DA BASE "dir-\xc4\xb0\xe6\x96\x87\xf0\x9f\x9a\x80"
#define DW DOC L"dir-\u0130\u6587\U0001f680"
#define BAD BASE "bad-\xed\xa0\x80.dat"
static U write_new(const W *path,U offset){
 H f=CreateFileW(path,0x40000000,0,0,1,0,0);
 U n=0;
 return (f!=(H)-1)&&WriteFile(f,input+offset,32,&n,0)&&n==32&&CloseHandle(f);
}
static U readback(const W *path,U slot){
 H f=CreateFileW(path,0x80000000,1,0,3,0,0);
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



 Two ca=(Two)GetProcAddress(dll,"CreateDirectoryA");
 One ra=(One)GetProcAddress(dll,"RemoveDirectoryA");
 One da=(One)GetProcAddress(dll,"DeleteFileA");
 Two ma=(Two)GetProcAddress(dll,"MoveFileA");
 Three mea=(Three)GetProcAddress(dll,"MoveFileExA");
 Two mw=(Two)GetProcAddress(dll,"MoveFileW");
 One gw=(One)GetProcAddress(dll,"GetFileAttributesW");
 One ga=(One)GetProcAddress(dll,"GetFileAttributesA");
 out[3]=(!!ca)|((!!ra)<<1)|((!!da)<<2)|((!!ma)<<3)|((!!mea)<<4)|((!!mw)<<5)|((!!gw)<<6)|((!!ga)<<7);
 out[5]=fresh;
 SetLastError(0);
 out[6]=!!GetProcAddress(dll,"MissingMoveExport467");
 out[7]=GetLastError();
 if(out[3]!=255)goto done;
 if(!fresh){
   CALL(8,ca(DA,0));CALL(10,gw(DW));CALL(12,ca(DA,0));
   out[14]=write_new(DW L"\\alpha",0);
   out[15]=write_new(DW L"\\beta",32);
   out[16]=write_new(DW L"\\gamma",64);
   out[17]=write_new(DW L"\\delta",96);
   CALL(18,ra(DA));
   CALL(20,ma(DA "\\alpha",DA "\\beta"));
   CALL(22,mea(DA "\\alpha",DA "\\beta",8));
   CALL(24,mea(DA "\\alpha",BAD,0));
   CALL(26,ca(BAD,0));CALL(28,ra(BAD));CALL(30,da(BAD));
   CALL(32,ma(BAD,DA "\\missing"));CALL(34,ma(DA "\\gamma",BAD));
   out[36]=readback(DW L"\\alpha",64);
   out[37]=readback(DW L"\\beta",72);
   CALL(38,mea(DA "\\alpha",DA "\\beta",1));
   CALL(40,ma(DA "\\gamma",DA "\\third"));
   CALL(42,mea(DA "\\delta",DA "\\fourth",0));
   CALL(44,mw(DW L"\\third",DW L"\\wide"));
   CALL(46,ga(DA "\\wide"));
   CALL(48,da(DA));
 }else{
   CALL(8,gw(DW));CALL(10,ra(DA));
 }
 out[50]=readback(DW L"\\beta",80);
 out[51]=readback(DW L"\\wide",88);
 out[52]=readback(DW L"\\fourth",96);
 if(fresh){
   CALL(12,da(DA "\\beta"));CALL(14,gw(DW L"\\beta"));
   CALL(16,da(DA "\\wide"));CALL(18,da(DA "\\fourth"));
   CALL(20,ra(DA));CALL(22,gw(DW));
 }
 done:
 out[56]=FreeLibrary(dll);
 file=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(file))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}

