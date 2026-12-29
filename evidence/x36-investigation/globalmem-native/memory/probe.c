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

typedef H (__stdcall *Alloc)(U,H);
typedef H (__stdcall *Unary)(H);
typedef B *(__stdcall *Lock)(H);
typedef H (__stdcall *FromPtr)(const void*);
static U out[2400];static U *volatile anchor=out;static B seed[128];
static U zero(volatile B *p,U n){U mask=0;for(U i=0;i<n;i++)mask|=p[i];return mask==0;}
void entry(void){
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1,n=0;
 if(fresh)CloseHandle(old);
 H f=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);
 if(!ReadFile(f,seed,128,&n,0)||n!=128||!CloseHandle(f))ExitProcess(81);

 InitCommonControls();
 H kernel=LoadLibraryA("KERNEL32.dll");
 Alloc alloc=(Alloc)GetProcAddress(kernel,"GlobalAlloc");
 Unary release=(Unary)GetProcAddress(kernel,"GlobalFree");
 Lock lock=(Lock)GetProcAddress(kernel,"GlobalLock");
 Window unlock=(Window)GetProcAddress(kernel,"GlobalUnlock");
 Unary size=(Unary)GetProcAddress(kernel,"GlobalSize");
 Window flags=(Window)GetProcAddress(kernel,"GlobalFlags");
 FromPtr handle=(FromPtr)GetProcAddress(kernel,"GlobalHandle");
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();out[2]=fresh;
 out[3]=GetProcAddress(kernel,"DefinitelyAbsentQA")==0;out[4]=GetLastError();
 out[5]=!!alloc;out[6]=!!release;out[7]=!!lock;out[8]=!!unlock;out[9]=!!size;out[10]=!!flags;out[11]=!!handle;
 for(U i=5;i<=11;i++)if(!out[i])goto report;
 U na=4117+seed[2*fresh],nb=4201+seed[2*fresh+1];out[12]=na;out[13]=nb;
 SetLastError(0);out[14]=!!alloc(0x80000000u,137);out[15]=GetLastError();
 H a=alloc(0x40,na),b=alloc(0x42,nb),c=alloc(2,0);
 out[16]=!!a;out[17]=!!b;out[18]=!!c;out[19]=a!=b&&a!=c&&b!=c;
 if(!a||!b||!c)goto report;
 out[20]=size(a)>=na;out[21]=size(b)>=nb;out[22]=(U)size(c);
 out[23]=flags(a);out[24]=flags(b);out[25]=flags(c);
 SetLastError(0);out[26]=!!lock(c);out[27]=GetLastError();
 out[28]=!release(c);
 B *fixed=lock(a);out[29]=(H)fixed==a;out[30]=flags(a);out[31]=handle(fixed)==a;
 B *first=lock(b);out[32]=!!first;out[33]=(H)first!=b&&first!=fixed;out[34]=flags(b);
 B *second=lock(b);out[35]=first==second;out[36]=flags(b);out[37]=handle(second)==b;
 if(!fixed||!first||!second||!out[20]||!out[21])goto report;
 out[38]=zero(fixed,na);out[39]=zero(first,nb);
 for(U i=0;i<na;i++)fixed[i]=(B)(seed[(i+fresh*33)&127]+i*29+7);
 for(U i=0;i<nb;i++)first[i]=(B)(seed[(i*7+fresh*15)&127]^((i*17+3)&255));
 out[40]=second[4096];out[41]=!!unlock(a);out[42]=flags(a);out[43]=!!unlock(b);out[44]=flags(b);
 second[4095]^=0x5a;second[4096]^=0x80;
 SetLastError(713);out[45]=unlock(b);out[46]=GetLastError();out[47]=flags(b);
 SetLastError(0);out[48]=unlock(b);out[49]=GetLastError();
 B *r=lock(b);out[50]=!!r;out[51]=flags(b);out[52]=handle(r)==b;
 if(!r)goto report;
 for(U i=0;i<nb;i++)((B*)(out+1248))[i]=r[i];
 SetLastError(812);out[53]=unlock(b);out[54]=GetLastError();
 out[55]=!release(b);
 H next=alloc(0x42,nb);out[56]=!!next;out[57]=next!=b;
 SetLastError(0);out[58]=!!lock(b);out[59]=GetLastError();
 SetLastError(0);out[60]=flags(b);out[61]=GetLastError();
 SetLastError(0);out[62]=(U)size(b);out[63]=GetLastError();
 SetLastError(0);out[64]=unlock(b);out[65]=GetLastError();
 SetLastError(0);out[66]=release(b)==b;out[67]=GetLastError();
 B *q=lock(next);out[68]=!!q;out[69]=q&&zero(q,nb);out[70]=handle(q)==next;
 out[71]=unlock(next);out[72]=!release(next);
 for(U i=0;i<na;i++)((B*)(out+96))[i]=fixed[i];
 out[73]=!release(a);out[74]=!release(0);
report:
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
