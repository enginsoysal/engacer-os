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
int _fltused=0;
static U out[160];
static U* volatile anchor=out;
static B input[128];
static void x87(int n,int d,U index){
 union{double v;U b[2];}q,delta;
 __asm__ volatile ("fildl %2\n\tfidivl %3\n\tfstl %0\n\tfimull %3\n\tfisubl %2\n\tfstpl %1"
    : "=m"(q.v),"=m"(delta.v) : "m"(n),"m"(d) : "st","memory");
 out[index]=q.b[0];out[index+1]=q.b[1];out[index+2]=delta.b[0];out[index+3]=delta.b[1];
}
void entry(void){
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1;
 if(fresh)CloseHandle(old);
 H file=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);U n=0;
 if(!ReadFile(file,input,sizeof(input),&n,0)||n!=sizeof(input)||!CloseHandle(file))ExitProcess(57);
 H dll=LoadLibraryA("msvcrt.dll");out[2]=!!dll;










 for(U i=0;i<128;i++)((B*)(out+16))[i]=input[i];
 out[5]=fresh;
 SetLastError(0);out[6]=!!GetProcAddress(dll,"_adjust_fdiv_wrong");out[7]=GetLastError();
 x87(4195835,3145727,64);
 x87((int)(input[fresh]+300),7,68);
 SetLastError(0);
 volatile U*p=(volatile U*)GetProcAddress(dll,"_adjust_fdiv");
 out[3]=!!p;out[4]=GetLastError();
 if(p){
   out[8]=*p;
   *p=out[16+fresh]|0x80000000u;
   out[9]=*p;
 }
 SetLastError(0);
 volatile U*q=(volatile U*)GetProcAddress(dll,"_adjust_fdiv");
 out[10]=p==q;out[11]=GetLastError();
 if(q){out[12]=*q;*q=out[9]^0xabcdef01u;if(p)out[13]=*p;}
 x87(4195835,3145727,72);

 out[56]=FreeLibrary(dll);
 file=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(file))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
