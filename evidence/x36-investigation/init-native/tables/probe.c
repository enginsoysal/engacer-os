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
typedef void (__cdecl *V)(void);
typedef int (__cdecl *E)(void);
typedef void (__cdecl *Init)(V*,V*);
typedef int (__cdecl *Check)(E*,E*);
static U out[160];
static U* volatile anchor=out;
static B input[128];
static Init run;
static Check check;
static void mark(U id){U j=out[60]++;if(j>=46)ExitProcess(96);out[64+j*2]=id;out[65+j*2]=input[id]^j;}
static void __cdecl a(void){mark(1);}
static void __cdecl b(void){mark(2);}
static void __cdecl c(void){mark(3);V nested[]={a,0,b};run(nested,nested+3);mark(4);}
static int __cdecl d(void){mark(5);return 0;}
static int __cdecl e(void){mark(6);return 0;}
static int __cdecl f(void){mark(7);return (int)out[8];}
static int __cdecl subcheck(void){mark(8);E nested[]={0,e,0,d};int r=check(nested,nested+4);mark(9);return r;}
static void __cdecl forbidden(void){mark(99);}
static int __cdecl bad(void){mark(98);return 70;}
void entry(void){
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1;
 if(fresh)CloseHandle(old);
 H file=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);U n=0;
 if(!ReadFile(file,input,sizeof(input),&n,0)||n!=sizeof(input)||!CloseHandle(file))ExitProcess(57);
 H dll=LoadLibraryA("msvcrt.dll");out[2]=!!dll;










 run=(Init)GetProcAddress(dll,"_initterm");
 check=(Check)GetProcAddress(dll,"_initterm_e");
 out[3]=!!run&&!!check;out[5]=fresh;
 SetLastError(0);out[6]=!!GetProcAddress(dll,"_initterm_none");out[7]=GetLastError();
 if(!out[3])goto done;
 for(U i=0;i<128;i++)((B*)(out+16))[i]=input[i];
 out[8]=(fresh?0x80000000u:0)+0x123400+input[fresh];
 V list[]={forbidden,a,0,b,c,0,b,a,forbidden};
 E ok[]={bad,0,d,0,subcheck,e,0,bad};
 E fail[]={bad,d,0,e,f,bad,e};
 run(list,list);out[9]=out[60];
 out[10]=(U)check(ok,ok);out[11]=out[60];
 run(list+1,list+8);out[12]=out[60];
 out[13]=(U)check(ok+1,ok+7);out[14]=out[60];
 out[15]=(U)check(fail+1,fail+7);out[48]=out[60];
 run(list+2,list+3);out[49]=(U)check(ok+1,ok+2);
 done:
 out[56]=FreeLibrary(dll);
 file=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(file))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
