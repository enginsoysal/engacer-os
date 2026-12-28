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







typedef H (__stdcall *Process)(void);
typedef U (__stdcall *Mask)(H,H*,H*);
API H CreateThread(void*,H,U(__stdcall*)(void*),void*,U,U*);
API U GetCurrentThreadId(void);
API U GetExitCodeThread(H,U*);
API U WaitForSingleObject(H,U);
static Process get;
static Mask mask;
static U out[64+8*24];
static U* volatile anchor=out;
static B input[128];
static U apic(void){
 U a=1,b,c=0,d;
 __asm__ volatile ("cpuid" : "+a"(a),"=b"(b),"+c"(c),"=d"(d));
 return b>>24;
}
static void capture(U i){
 U *r=out+64+24*i;
 H *guards=(H*)(r+8);
 for(U j=0;j<6;j++)guards[j]=~(H)0-101*j;
 H proc=get();r[0]=proc==~(H)0;r[1]=GetCurrentThreadId();
 r[2]=apic();
 SetLastError(0);
 r[3]=mask(i==1?(H)0x1471:proc,i==2?0:i==4?(H*)1:guards+1,i==3?0:i==5?(H*)1:guards+4);
 r[4]=GetLastError();r[5]=apic();
}
static U __stdcall work(void *unused){capture(6);return 172;}
void entry(void){
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1;
 if(fresh)CloseHandle(old);
 H file=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);U n=0;
 if(!ReadFile(file,input,sizeof(input),&n,0)||n!=sizeof(input)||!CloseHandle(file))ExitProcess(57);
 H dll=LoadLibraryA("KERNEL32.DLL");out[2]=!!dll;








 get=(Process)GetProcAddress(dll,"GetCurrentProcess");
 mask=(Mask)GetProcAddress(dll,"GetProcessAffinityMask");
 out[3]=(!!get)|((!!mask)<<1);out[5]=fresh;
 SetLastError(0);out[6]=!!GetProcAddress(dll,"MissingAffinity296");out[7]=GetLastError();
 if(out[3]!=3)goto done;
 for(U i=0;i<128;i++)((B*)(out+16))[i]=input[i];
 for(U i=0;i<=5;i++)capture(i);
 H t=CreateThread(0,0,work,0,0,out+9);
 out[8]=!!t;
 out[10]=WaitForSingleObject(t,8000);out[11]=GetExitCodeThread(t,out+12);out[13]=CloseHandle(t);
 capture(7);
 done:
 out[56]=FreeLibrary(dll);
 file=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(file))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}


