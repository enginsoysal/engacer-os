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
typedef struct {int type;char*name;double arg1,arg2,retval;} Error;
typedef int (__cdecl *Callback)(Error*);
typedef void (__cdecl *Install)(Callback);
typedef double (__cdecl *Root)(double);
typedef int* (__cdecl *ErrorSlot)(void);
static U out[160];
static U* volatile anchor=out;
static B input[128];
static double custom;
static void capture(U at,double x){union{double d;U u[2];} f;f.d=x;out[at]=f.u[0];out[at+1]=f.u[1];}
static void seen(Error*e,U which){
 U j=out[8]++;if(!e||!e->name||j>=4)ExitProcess(33);
 U at=96+12*j;out[at]=which;out[at+1]=e->type;
 for(U q=0;q<5;q++)((B*)(out+at+2))[q]=e->name[q];
 capture(at+4,e->arg1);capture(at+6,e->arg2);capture(at+8,e->retval);
}
static int __cdecl accept(Error*e){seen(e,1);e->retval=custom;return 1;}
static int __cdecl refuse(Error*e){seen(e,2);return 0;}
void entry(void){
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1;
 if(fresh)CloseHandle(old);
 H file=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);U n=0;
 if(!ReadFile(file,input,sizeof(input),&n,0)||n!=sizeof(input)||!CloseHandle(file))ExitProcess(57);
 H dll=LoadLibraryA("msvcrt.dll");out[2]=!!dll;










 Install install=(Install)GetProcAddress(dll,"__setusermatherr");
 Root root=(Root)GetProcAddress(dll,"sqrt");
 ErrorSlot slot=(ErrorSlot)GetProcAddress(dll,"_errno");
 out[3]=!!install&&!!root&&!!slot;out[5]=fresh;
 SetLastError(0);out[6]=!!GetProcAddress(dll,"__no_matherr");out[7]=GetLastError();
 if(!out[3])goto done;
 for(U i=0;i<128;i++)((B*)(out+16))[i]=input[i];
 int*err=slot();if(!err)goto done;
 int n0=1+input[fresh];custom=(double)n0+0.125;
 out[9]=sizeof(Error);
 *err=17;capture(64,root(-(double)n0));out[10]=*err;
 install(accept);
 *err=18;capture(66,root(2.0));out[11]=*err;
 capture(68,root((double)(n0*n0)));
 capture(70,root(-0.0));
 capture(72,root(-5.25));out[12]=*err;
 install(refuse);
 *err=19;capture(74,root(-6.5));out[13]=*err;
 install(accept);
 *err=20;capture(76,root(-7.75));out[14]=*err;
 install(0);
 *err=21;capture(78,root(-8.125));out[15]=*err;
 out[48]=slot()==err;
 for(U j=0;j<8;j++)capture(80+2*(j%8),root((double)(1+input[j+2])));
 done:
 out[56]=FreeLibrary(dll);
 file=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(file))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
