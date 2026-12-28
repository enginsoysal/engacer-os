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








typedef unsigned long long Q;
typedef U (__stdcall *Query)(H,void*);
typedef U (__stdcall *Time)(H,Q*,Q*,Q*);
typedef U (__stdcall *Set)(const W*,U);
static Query query;
static U out[64+8*20];
static U* volatile anchor=out;
static B input[128];
static const W *paths[]={DOC L"record-1.bin",DOC L"record-2.bin"};
static void capture(U i,H handle){
 U *r=out+64+20*i;
 for(U j=0;j<20;j++)r[j]=0xcccccccc;
 SetLastError(0);
 r[0]=query(handle,r+4);r[1]=GetLastError();
}
void entry(void){
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1;
 if(fresh)CloseHandle(old);
 H file=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);U n=0;
 if(!ReadFile(file,input,sizeof(input),&n,0)||n!=sizeof(input)||!CloseHandle(file))ExitProcess(57);
 H dll=LoadLibraryA("KERNEL32.DLL");out[2]=!!dll;










 query=(Query)GetProcAddress(dll,"GetFileInformationByHandle");
 Time settime=(Time)GetProcAddress(dll,"SetFileTime");
 Set attrs=(Set)GetProcAddress(dll,"SetFileAttributesW");
 out[3]=(!!query)|((!!settime)<<1)|((!!attrs)<<2);out[5]=fresh;
 SetLastError(0);out[6]=!!GetProcAddress(dll,"MissingInfo296");out[7]=GetLastError();
 if(out[3]!=7)goto done;
 for(U i=0;i<128;i++)((B*)(out+16))[i]=input[i];
 if(!fresh)for(U i=0;i<2;i++){
    H f=CreateFileW(paths[i],0x40000000,0,0,1,0,0);
    U bytes=1+64*i+(input[i]&63);
    out[8+i]=f!=(H)-1&&WriteFile(f,input,bytes,&n,0)&&n==bytes&&CloseHandle(f);
    f=CreateFileW(paths[i],0xc0000000,0,0,3,0,0);
    Q tm[3];for(U j=0;j<3;j++)tm[j]=133000000000000000ull+10000000ull*(3*i+j)+input[2+3*i+j];
    out[10+i]=settime(f,tm,tm+1,tm+2)&&CloseHandle(f);
    out[12+i]=attrs(paths[i],i?0x24:0x22);
 }
 H a=CreateFileW(paths[0],0x80000000,1,0,3,0,0);
 H b=CreateFileW(paths[0],0x80000000,1,0,3,0,0);
 H c=CreateFileW(paths[1],0x80000000,1,0,3,0,0);
 out[14]=a!=b&&b!=c&&a!=c;
 capture(0,a);capture(1,b);capture(2,c);
 capture(3,(H)0x7211);
 out[48]=CloseHandle(a);
 capture(4,a);capture(5,b);
 SetLastError(0);out[51]=query(b,0);out[52]=GetLastError();
 out[49]=CloseHandle(b);out[50]=CloseHandle(c);
 capture(6,b);capture(7,c);
 done:
 out[56]=FreeLibrary(dll);
 file=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(file))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}


