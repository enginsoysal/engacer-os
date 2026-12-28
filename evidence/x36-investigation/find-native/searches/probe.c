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





typedef H (__stdcall *First)(const void*,void*);
typedef U (__stdcall *Next)(H,void*);
typedef U (__stdcall *Close)(H);
static First ff[2];
static Next next[2];
static Close release;
static U out[128+26*160];
static U* volatile anchor=out;
static B input[128];
#define BASE "C:\\Users\\Owner\\Documents\\"
#define UNAME "scan-\xc4\xb0\xe6\x96\x87\xf0\x9f\x9a\x80.dat"
#define WNAME L"scan-\u0130\u6587\U0001f680.dat"
static const W *paths[]={DOC WNAME,DOC L"scan-1.dat",DOC L"scan-2.dat",DOC L"scan-3.bin",DOC L"extra.dat"};
static H measure(U slot,U wide,U op,const void *path,H handle){
 U *r=out+128+slot*160;
 for(U i=0;i<160;i++)r[i]=0xcccccccc;
 r[0]=op;r[1]=wide;
 SetLastError(0x731);
 H result=op==0?ff[wide](path,r+8):op==1?next[wide](handle,r+8):release(handle);
 r[2]=GetLastError();r[3]=(U)result;
#ifdef _WIN64
 r[4]=(U)(result>>32);
#else
 r[4]=0;
#endif
 return result;
}
void entry(void){
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1;
 if(fresh)CloseHandle(old);
 H file=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);U n=0;
 if(!ReadFile(file,input,sizeof(input),&n,0)||n!=sizeof(input)||!CloseHandle(file))ExitProcess(57);
 H dll=LoadLibraryA("KERNEL32.DLL");out[2]=!!dll;






 ff[0]=(First)GetProcAddress(dll,"FindFirstFileA");ff[1]=(First)GetProcAddress(dll,"FindFirstFileW");
 next[0]=(Next)GetProcAddress(dll,"FindNextFileA");next[1]=(Next)GetProcAddress(dll,"FindNextFileW");
 release=(Close)GetProcAddress(dll,"FindClose");
 out[3]=(!!ff[0])|((!!ff[1])<<1)|((!!next[0])<<2)|((!!next[1])<<3)|((!!release)<<4);out[5]=fresh;
 SetLastError(0);
 out[6]=!!GetProcAddress(dll,"MissingFindExport296");out[7]=GetLastError();
 if(out[3]!=31)goto done;
 if(!fresh)for(U i=0;i<5;i++){
    H f=CreateFileW(paths[i],0x40000000,0,0,1,0,0);
    U bytes=1+22*i+(input[i]&15);
    if(f!=(H)-1&&WriteFile(f,input,bytes,&n,0)&&n==bytes&&CloseHandle(f))out[4]++;
 }
 H a=measure(0,0,0,BASE "scan-*.dat",0);
 H b=measure(1,1,0,DOC L"scan-?.dat",0);
 measure(2,0,1,0,a);
 measure(3,1,1,0,b);
 measure(4,1,1,0,b);
 measure(5,1,2,0,b);
 measure(6,0,1,0,a);
 measure(7,0,1,0,a);
 measure(8,0,2,0,a);
 H c=measure(9,1,0,DOC WNAME,0);
 measure(10,0,2,0,a);
 measure(11,1,1,0,b);
 measure(12,1,1,0,c);
 measure(13,1,2,0,c);
 H d=measure(14,0,0,BASE UNAME,0);
 measure(15,0,1,0,d);
 measure(16,0,2,0,d);
 measure(17,0,0,BASE "none-*.dat",0);
 measure(18,1,0,DOC L"none-*.dat",0);
 H e=measure(19,1,0,DOC L"scan-*.dat",0);
 measure(20,1,1,0,e);measure(21,1,1,0,e);measure(22,1,1,0,e);
 measure(23,1,2,0,e);measure(24,1,2,0,e);measure(25,1,1,0,e);
 done:
 out[56]=FreeLibrary(dll);
 file=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(file))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}


