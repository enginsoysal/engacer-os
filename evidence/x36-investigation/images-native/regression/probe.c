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
static U out[64];static U *volatile anchor=out;static B seed[128];
static struct {U left[2];Class object;U right[2];} box;
static U badSize[]={7,32},badGroup[]={8,0x80000000u},good[]={8,32};
void entry(void){
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1,n=0;
 if(fresh)CloseHandle(old);
 H f=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);
 if(!ReadFile(f,seed,128,&n,0)||n!=128||!CloseHandle(f))ExitProcess(81);
 H controls=LoadLibraryA("COMCTL32.dll"),user=LoadLibraryA("USER32.dll");
 Init init=(Init)GetProcAddress(controls,"InitCommonControlsEx");
 Info info=(Info)GetProcAddress(user,"GetClassInfoW");
 Create create=(Create)GetProcAddress(user,"CreateWindowExW");
 Send send=(Send)GetProcAddress(user,"SendMessageW");
 Window destroy=(Window)GetProcAddress(user,"DestroyWindow");
#if defined(_WIN64)
 Window update=(Window)GetProcAddress(user,"UpdateWindow");
 if(!update)ExitProcess(85);
#endif
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();out[2]=fresh;
 out[3]=GetProcAddress(controls,"DefinitelyAbsentQA")==0;out[4]=GetLastError();
 out[5]=!!init;out[6]=!!info;out[7]=!!create;out[8]=!!send;out[9]=!!destroy;
 if(!init||!info||!create||!send||!destroy)goto report;
 box.left[0]=0xfa2e4c01;box.left[1]=0x8612cabd;box.right[0]=0x6da874e3;box.right[1]=0x1244e2ff;
 SetLastError(0);out[10]=init(badSize);out[11]=GetLastError();
 SetLastError(0);out[12]=init(badGroup);out[13]=GetLastError();
 SetLastError(0);out[14]=info(0,UNKNOWN,&box.object);out[15]=GetLastError();
#if !defined(_WIN64)
 SetLastError(0);out[43]=info(0,PROGRESS,&box.object);out[44]=GetLastError();
#endif
 if(fresh){out[16]=init(good);out[45]=info(0,PROGRESS,&box.object);}
 InitCommonControls();
 out[17]=info(0,PROGRESS,&box.object);out[18]=!!box.object.proc;
 if(!fresh)out[16]=init(good);
 out[19]=info(0,PROGRESS,&box.object);
 out[20]=box.left[0];out[21]=box.left[1];out[22]=box.right[0];out[23]=box.right[1];
 SetLastError(0);H wrong=create(0,UNKNOWN,L"",0x10000000,140,150,400,48,0,0,0,0);
 out[24]=!!wrong;out[25]=GetLastError();if(wrong)destroy(wrong);
 H h=create(0,PROGRESS,L"Independent progress",0x10000000,140,150,400,48,0,0,0,0);
 out[26]=!!h;if(!h){out[27]=GetLastError();goto report;}
 out[28]=(U)send(h,0x408,0,0);
 for(U i=0;i<2;i++){
  U *r=out+30+i*5;
  U value=fresh?(i?18+seed[1]%12:70+seed[0]%13):(i?76:24);
  r[0]=value;r[1]=(U)send(h,0x402,value,0);r[2]=(U)send(h,0x408,0,0);
#if defined(_WIN64)
  r[3]=update(h);
#endif
  Sleep(5500);
  r[4]=(U)send(h,0x408,0,0);
 }
 out[40]=destroy(h);SetLastError(0);out[41]=destroy(h);out[42]=GetLastError();
report:
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
