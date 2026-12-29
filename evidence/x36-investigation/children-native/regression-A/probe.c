/* Freestanding Windows caller. COMCTL32 InitCommonControls is linked by ordinal only. */
typedef unsigned U;typedef __UINTPTR_TYPE__ H;typedef unsigned short W;typedef unsigned char B;
#define API __declspec(dllimport) __stdcall
#define DOC L"C:\\Users\\Owner\\Documents\\"
#define PROGRESS L"msctls_progress32"
#define UNKNOWN L"ProgressClassAbsentQA"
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
API void Sleep(U);
API void InitCommonControls(void);
typedef struct {U style;H proc;int clsExtra,winExtra;H instance,icon,cursor,background;const W *menu,*name;} Class;
_Static_assert(sizeof(Class)==(sizeof(H)==4?40:72),"WNDCLASSW");
typedef U (__stdcall *Init)(U*);
typedef U (__stdcall *Info)(H,const W*,Class*);
typedef H (__stdcall *Create)(U,const W*,const W*,U,int,int,int,int,H,H,H,void*);
typedef U (__stdcall *Window)(H);
typedef H (__stdcall *Send)(H,U,H,H);

typedef struct {U size;H owner,instance;const W *body,*caption;U style;H icon,context,callback;U lang;} Box;
_Static_assert(sizeof(Box)==(sizeof(H)==4?40:80),"MSGBOXPARAMSW");
typedef int (__stdcall *Indirect)(const Box*);
typedef int (__stdcall *Direct)(H,const W*,const W*,U);
static U out[32];static U *volatile anchor=out;static B seed[128];
static W title1[]=L"Trial 000",title2[]=L"Closure 000",body1[]=L"Red 000",body2[]=L"Green lantern 000";
static void digits(W *p,U k){for(U i=0;i<3;i++)p[i]='0'+seed[k+i]%10;}
static Box box;
void entry(void){
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1,n=0;
 if(fresh)CloseHandle(old);
 H f=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);
 if(!ReadFile(f,seed,128,&n,0)||n!=128||!CloseHandle(f))ExitProcess(81);

 InitCommonControls();
 H user=LoadLibraryA("USER32.dll");
 Indirect indirect=(Indirect)GetProcAddress(user,"MessageBoxIndirectW");
 Direct direct=(Direct)GetProcAddress(user,"MessageBoxW");
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();out[2]=fresh;
 out[3]=GetProcAddress(user,"DefinitelyAbsentQA")==0;out[4]=GetLastError();
 out[5]=!!indirect;out[6]=!!direct;
 if(!indirect||!direct)goto report;
 U k=fresh*12;
 digits(title1+6,k);digits(title2+8,k+3);digits(body1+4,k+6);digits(body2+14,k+9);
 box.size=sizeof(box)-1;box.body=body1;box.caption=title1;box.style=0x104;
 SetLastError(0);out[7]=indirect(&box);out[8]=GetLastError();
 box.size=sizeof(box);box.style=7;
 SetLastError(0);out[9]=indirect(&box);out[10]=GetLastError();
 SetLastError(0);out[11]=direct(0,body1,title1,7);out[12]=GetLastError();
 box.style=0x104;
 Sleep(1800);
 out[13]=indirect(&box);
 Sleep(2800);
 out[14]=direct(0,body2,title1,1);
 Sleep(2800);
 box.caption=title2;box.body=body2;box.style=4;
 out[15]=indirect(&box);
 Sleep(2800);
 out[16]=box.size;out[17]=box.style;out[18]=box.caption==title2;out[19]=box.body==body2;
report:
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
