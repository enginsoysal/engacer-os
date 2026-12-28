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
API H CreateThread(void*,H,U(__stdcall*)(void*),void*,U,U*);
API U WaitForSingleObject(H,U);
API U GetCurrentThreadId(void);
typedef void (__cdecl *NoArg)(void);
typedef void (__cdecl *Status)(int);
static U out[48];
static U* volatile anchor=out;
typedef int (__cdecl *Callback)(void);
typedef Callback (__cdecl *OnExit)(Callback);
static OnExit reg;
static const W *paths[]={DOC L"report.bin",DOC L"restart.bin",DOC L"third.bin",DOC L"fourth.bin",DOC L"returned.bin"};
static void save(U i){
 U n=0;H file=CreateFileW(paths[i],0x40000000,0,0,2,0,0);
 if(!WriteFile(file,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(file))ExitProcess(83);
}

static void emit(U digit){
 out[8]=10*out[8]+digit;
 ++out[11];
 save(out[5]);
}
static int __cdecl a(void){emit(1);return 11;}
static int __cdecl d(void){emit(4);return 44;}
static int __cdecl b(void){emit(2);out[12]=reg(d)==d;return 22;}
static int __cdecl c(void){emit(3);return 33;}
static int __cdecl e(void){emit(5);return 55;}
void entry(void){
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();
 U i=0;
 for(;i<4;i++){H f=CreateFileW(paths[i],0x80000000,1,0,3,0,0);if(f==(H)-1)break;CloseHandle(f);}
 if(i==4)ExitProcess(86);
 H file=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);U n=0;
 if(!ReadFile(file,out+16,128,&n,0)||n!=128||!CloseHandle(file))ExitProcess(57);
 H dll=LoadLibraryA("msvcrt.dll");out[2]=!!dll;

 reg=(OnExit)GetProcAddress(dll,"_onexit");
 NoArg ce=(NoArg)GetProcAddress(dll,"_cexit");
 Status finish=(Status)GetProcAddress(dll,"exit");
 Status quick=(Status)GetProcAddress(dll,"_exit");
 out[3]=!!reg&&!!ce&&!!finish&&!!quick;out[4]=GetCurrentThreadId();out[5]=i;
 SetLastError(0);out[6]=!!GetProcAddress(dll,"_xnosuchexit");out[7]=GetLastError();
 if(!out[3])ExitProcess(82);
 out[9]=100+32*i+(out[16+i]%31);
 out[10]=reg(a)==a&&reg(b)==b&&reg(c)==c;
 save(i);
 if(i==1||i==3){
    ce();out[13]=out[8];ce();out[14]=out[8];
    out[15]=reg(e)==e;
    save(i);
 }
 if(i<2)finish(out[9]);else quick(out[9]);
 save(4);ExitProcess(86);
}
