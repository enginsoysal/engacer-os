/* Independent image-list lifecycle and drawing, no CRT. */
typedef unsigned U;typedef __UINTPTR_TYPE__ H;typedef unsigned short W;typedef unsigned char B;
#define API __declspec(dllimport) __stdcall
#define DOC L"C:\\Users\\Owner\\Documents\\"
#define PROGRESS L"msctls_progress32"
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
typedef U (__stdcall *Bool)(H);
typedef H (__stdcall *Send)(H,U,H,H);
typedef H (__stdcall *Get)(H);
typedef U (__stdcall *Release)(H,H);
typedef H (__stdcall *Load)(H,const W*,U,int,int,U);
typedef U (__stdcall *Icon)(H,int,int,H,int,int,U,H,U);
typedef H (__stdcall *List)(int,int,U,int,int);
typedef U (__stdcall *Add)(H,H,U);
typedef U (__stdcall *Size)(H,U*,U*);
typedef U (__stdcall *Draw)(H,int,H,int,int,U);
static U out[80];static U *volatile anchor=out;static B seed[128];
static Class wc;

static U good[]={8,32};
void entry(void){
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1,n=0;
 if(fresh)CloseHandle(old);
 H f=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);
 if(!ReadFile(f,seed,128,&n,0)||n!=128||!CloseHandle(f))ExitProcess(81);
 H controls=LoadLibraryA("COMCTL32.dll"),user=LoadLibraryA("USER32.dll"),gdi=LoadLibraryA("GDI32.dll");
 Init init=(Init)GetProcAddress(controls,"InitCommonControlsEx");
 Info info=(Info)GetProcAddress(user,"GetClassInfoW");
 Create create=(Create)GetProcAddress(user,"CreateWindowExW");
 Send send=(Send)GetProcAddress(user,"SendMessageW");
 Bool destroy=(Bool)GetProcAddress(user,"DestroyWindow");
 Get get=(Get)GetProcAddress(user,"GetDC");
 Release release=(Release)GetProcAddress(user,"ReleaseDC");
 Load load=(Load)GetProcAddress(user,"LoadImageW");
 Icon paint=(Icon)GetProcAddress(user,"DrawIconEx");
 Bool dispose=(Bool)GetProcAddress(user,"DestroyIcon");
 Bool del=(Bool)GetProcAddress(gdi,"DeleteObject");
 List list=(List)GetProcAddress(controls,"ImageList_Create");
 Bool drop=(Bool)GetProcAddress(controls,"ImageList_Destroy");
 Bool count=(Bool)GetProcAddress(controls,"ImageList_GetImageCount");

 Add add=(Add)GetProcAddress(controls,"ImageList_AddMasked");
 Draw draw=(Draw)GetProcAddress(controls,"ImageList_Draw");
#if defined(_WIN64)
 Bool update=(Bool)GetProcAddress(user,"UpdateWindow");
 if(!update)ExitProcess(85);
#endif
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();out[2]=fresh;
 out[3]=GetProcAddress(controls,"DefinitelyAbsentQA")==0;out[4]=GetLastError();
 out[5]=!!init;out[6]=!!info;out[7]=!!create;out[8]=!!send;out[9]=!!destroy;
 out[10]=!!get;out[11]=!!release;out[12]=!!load;out[13]=!!del;out[14]=!!list;
 out[15]=!!drop;out[16]=!!count;out[17]=(paint&&dispose);out[18]=!!add;out[19]=!!draw;
 for(U i=5;i<20;i++)if(!out[i])goto report;
 InitCommonControls();out[20]=init(good);out[21]=info(0,PROGRESS,&wc);
 H h=create(0,PROGRESS,L"Independent images",0x10000000,140,150,400,280,0,0,0,0);
 out[22]=!!h;if(!h){out[23]=GetLastError();goto report;}
 out[24]=(U)send(h,0x402,50,0);out[25]=(U)send(h,0x408,0,0);
#if defined(_WIN64)
 out[26]=update(h);
#endif
 Sleep(4200);

 SetLastError(0);out[27]=!!load(0,(const W*)710,1,0,0,0);out[28]=GetLastError();
 SetLastError(0);out[29]=!!load(0,(const W*)349,0,0,0,0);out[30]=GetLastError();
 H b=load(0,(const W*)172,0,0,0,0);out[31]=!!b;
 H i=load(0,(const W*)349,1,0,0,0);out[32]=!!i;
 H j=load(0,(const W*)349,1,32,32,0);out[33]=!!j;out[34]=j!=i;
 H l=list(16,16,0x21,1,1);out[35]=!!l;if(!l||!b||!i||!j)goto report;
 out[36]=add(l,b,0x291bd3);out[37]=count(l);
 out[38]=del(b);SetLastError(0);out[39]=del(b);out[40]=GetLastError();
 H dc=get(h);out[41]=!!dc;
 int shift=fresh?53:0;
 out[42]=draw(l,0,dc,36,60+shift,1);
 out[43]=paint(dc,120,60+shift,i,16,16,0,0,3);
 out[44]=paint(dc,230,60+shift,i,32,32,0,0,3);
 out[45]=dispose(i);
 SetLastError(0);out[46]=dispose(i);out[47]=GetLastError();
 SetLastError(0);out[48]=paint(dc,60,60+shift,i,16,16,0,0,3);out[49]=GetLastError();
 out[50]=paint(dc,304,60+shift,j,0,0,0,0,3);
 out[51]=dispose(j);out[52]=release(h,dc);out[53]=drop(l);
 Sleep(5300);
 out[54]=destroy(h);SetLastError(0);out[55]=destroy(h);out[56]=GetLastError();
report:
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
