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

typedef H (__stdcall *NewMenu)(void);
typedef U (__stdcall *Append)(H,U,H,const W*);
typedef int (__stdcall *Count)(H);
typedef U (__stdcall *Id)(H,int);
typedef U (__stdcall *Track)(H,U,int,int,int,H,const void*);
static U out[48];static U *volatile anchor=out;static B seed[128];
static U good[]={8,32};static Class wc;
static W a[]=L"Alpha 000",b[]=L"Delta 000";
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

 Window destroy=(Window)GetProcAddress(user,"DestroyWindow");
 NewMenu make=(NewMenu)GetProcAddress(user,"CreatePopupMenu");
 Window is=(Window)GetProcAddress(user,"IsMenu");
 Append add=(Append)GetProcAddress(user,"AppendMenuW");
 Count count=(Count)GetProcAddress(user,"GetMenuItemCount");
 Id id=(Id)GetProcAddress(user,"GetMenuItemID");
 Window drop=(Window)GetProcAddress(user,"DestroyMenu");
 Track track=(Track)GetProcAddress(user,"TrackPopupMenu");
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();out[2]=fresh;
 out[3]=GetProcAddress(user,"DefinitelyAbsentQA")==0;out[4]=GetLastError();
 out[5]=!!init;out[6]=!!info;out[7]=!!create;out[8]=!!destroy;
 out[9]=!!make;out[10]=!!is;out[11]=!!add;out[12]=!!count;out[13]=!!id;out[14]=!!drop;out[15]=!!track;
 for(U i=5;i<=15;i++)if(!out[i])goto report;
 InitCommonControls();out[16]=init(good);out[17]=info(0,PROGRESS,&wc);
 H h=create(0,PROGRESS,L"Menu selection",0x10000000,141,95,410,310,0,0,0,0);
 H menu=make();out[18]=!!h;out[19]=is(menu);if(!h||!menu)goto report;
 U j=fresh*9,first=200+seed[j],disabled=500+seed[j+1],last=800+seed[j+2];
 for(U i=0;i<3;i++){a[i+6]='0'+seed[j+3+i]%10;b[i+6]='0'+seed[j+6+i]%10;}
 out[20]=add(menu,0,first,a);out[21]=add(menu,1,disabled,L"Inactive");out[22]=add(menu,0x800,0,0);out[23]=add(menu,0,last,b);
 out[24]=count(menu);out[25]=id(menu,0);out[26]=id(menu,1);out[27]=id(menu,3);
 Sleep(2400);
 out[28]=track(menu,0x100,165,167,0,h,0);
 out[29]=count(menu);out[30]=is(menu);
 Sleep(2600);
 out[31]=track(menu,0x100,165,167,0,h,0);
 out[32]=count(menu);out[33]=is(menu);
 Sleep(2600);
 out[34]=drop(menu);
 SetLastError(0);out[35]=track(menu,0x100,165,167,0,h,0);out[36]=GetLastError();
 out[37]=destroy(h);
report:
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
