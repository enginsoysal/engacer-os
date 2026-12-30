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

typedef H (__stdcall *Loader)(H,H);
typedef W (__stdcall *Register)(Class*);
typedef U (__stdcall *Remove)(const W*,H);
typedef U (__stdcall *Getter)(H,int);
typedef U (__stdcall *Setter)(H,int,int);

typedef U (__stdcall *Name)(H,W*,int);
typedef U (__stdcall *Owner)(H,U*);
typedef U (__stdcall *Thread)(void*);
typedef H (__stdcall *Start)(H,H,Thread,void*,U,U*);
typedef U (__stdcall *Wait)(H,U);
typedef U (__stdcall *Tid)(void);
static U out[128];static U *volatile anchor=out;static B seed[128];
static Class wc;
static W title[]=L"QA\u00c9\u03b2034Owner";
static H first;
static Send def;static Name name;static Owner owner;static Tid tid;
static Create create;static Window destroy;
__declspec(dllexport) __attribute__((noinline)) H __stdcall on_message(H h,U msg,H w,H l){
 if(msg==129)return 1;
 if(msg==1)return 0;
 return def(h,msg,w,l);
}
static void check(H h,U i,int count){
 W b[32];for(U j=0;j<32;j++)b[j]=0x6acd;
 out[i]=name(h,b+1,count);
 for(U j=0;j<32;j+=2)out[i+1+j/2]=b[j]|((U)b[j+1]<<16);
}
static U __stdcall worker(void *arg){
 out[10]=tid();
 out[11]=owner(first,out+12);
 H b=create(0,title,L"Worker",0x10000000,580,105,405,252,0,0,0,0);
 out[13]=!!b;out[14]=b!=first;
 if(b){out[15]=owner(b,out+16);out[17]=owner(b,0);check(b,91,28);out[18]=destroy(b);}
 return 0;
}
void entry(void){
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1,n=0;
 if(fresh)CloseHandle(old);
 H f=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);
 if(!ReadFile(f,seed,128,&n,0)||n!=128||!CloseHandle(f))ExitProcess(81);
 H controls=LoadLibraryA("COMCTL32.dll"),user=LoadLibraryA("USER32.dll");

 H k32=LoadLibraryA("KERNEL32.dll");
 (void)controls;
 Start start=(Start)GetProcAddress(k32,"CreateThread");
 Wait wait=(Wait)GetProcAddress(k32,"WaitForSingleObject");
 tid=(Tid)GetProcAddress(k32,"GetCurrentThreadId");
 Register reg=(Register)GetProcAddress(user,"RegisterClassW");
 Remove remove=(Remove)GetProcAddress(user,"UnregisterClassW");
 def=(Send)GetProcAddress(user,"DefWindowProcW");
 create=(Create)GetProcAddress(user,"CreateWindowExW");
 destroy=(Window)GetProcAddress(user,"DestroyWindow");
 name=(Name)GetProcAddress(user,"GetClassNameW");
 owner=(Owner)GetProcAddress(user,"GetWindowThreadProcessId");
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();out[2]=fresh;
 out[3]=GetProcAddress(user,"DefinitelyAbsentQA")==0;out[4]=GetLastError();
 if(!name||!owner||!start||!wait||!tid||!reg||!remove||!create||!destroy||!def)goto report;
 InitCommonControls();
 out[5]=tid();
 for(U i=0;i<3;i++)title[4+i]='0'+seed[8*fresh+i]%10;
 wc.name=title;wc.style=3;wc.proc=(H)on_message;
 W atom=reg(&wc);out[6]=atom!=0;if(!atom)goto report;
 first=create(0,title,L"Main",0x10000000,142,107,412,254,0,0,0,0);
 if(!first)goto report;
 out[7]=owner(first,out+8);out[9]=owner(first,0);
 check(first,40,28);check(first,57,6);check(first,74,1);
 H th=start(0,0,worker,0,0,out+19);
 if(!th)goto report;
 out[20]=wait(th,30000);out[21]=CloseHandle(th);
 W buf[20];
 SetLastError(0);out[22]=name(first,0,6);out[23]=GetLastError();
 SetLastError(0);out[24]=name(first,buf,0);out[25]=GetLastError();
 out[26]=destroy(first);
 H c=create(0,(const W*)(H)atom,L"Reused",0x10000000,142,107,412,254,0,0,0,0);
 out[27]=!!c;out[28]=c!=first;
 SetLastError(0);out[29]=owner(first,0);out[30]=GetLastError();
 SetLastError(0);out[31]=name(first,buf,19);out[32]=GetLastError();
 out[33]=owner(c,out+34);check(c,108,28);
 out[35]=destroy(c);out[36]=remove(title,0);
 SetLastError(0);out[37]=owner(0,0);out[38]=GetLastError();
report:
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
