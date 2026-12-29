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

typedef struct {int l,t,r,b;} Rect;
typedef struct {int w,h;} Size;
typedef U (__stdcall *Fill)(H,const Rect*,H);
typedef H (__stdcall *Solid)(U);
typedef H (__stdcall *Get)(H);
typedef U (__stdcall *Release)(H,H);
typedef U (__stdcall *Draw)(H,const W*,int,Rect*,U);
typedef U (__stdcall *Extent)(H,const W*,int,Size*);
typedef U (__stdcall *Emit)(H,int,int,const W*,int);
typedef U (__stdcall *Set)(H,U);
static U out[96];static U *volatile anchor=out;static B seed[128];
static Class wc;
static U good[]={8,32};
static W line[]=L"QA & \u00e9x Z 99";
static W plain[]=L"QA & ex Z 99";
static struct {U left;Rect rc;Size sz;U right;} pack;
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

 Window destroy=(Window)GetProcAddress(user,"DestroyWindow");
 Get get=(Get)GetProcAddress(user,"GetDC");
 Release release=(Release)GetProcAddress(user,"ReleaseDC");
 Fill fill=(Fill)GetProcAddress(user,"FillRect");
 Solid solid=(Solid)GetProcAddress(gdi,"CreateSolidBrush");
 Window del=(Window)GetProcAddress(gdi,"DeleteObject");
 Draw draw=(Draw)GetProcAddress(user,"DrawTextW");
 Extent extent=(Extent)GetProcAddress(gdi,"GetTextExtentPoint32W");
 Emit emit=(Emit)GetProcAddress(gdi,"TextOutW");
 Set text=(Set)GetProcAddress(gdi,"SetTextColor"),back=(Set)GetProcAddress(gdi,"SetBkColor"),mode=(Set)GetProcAddress(gdi,"SetBkMode");
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();out[2]=fresh;
 out[3]=GetProcAddress(user,"DefinitelyAbsentQA")==0;out[4]=GetLastError();
 out[5]=!!init;out[6]=!!info;out[7]=!!create;out[8]=!!destroy;out[9]=!!get;out[10]=!!release;
 out[11]=!!fill;out[12]=!!solid;out[13]=!!del;out[14]=!!draw;out[15]=!!extent;out[16]=!!emit;
 out[17]=!!text;out[18]=!!back;out[19]=!!mode;
 for(U i=5;i<20;i++)if(!out[i])goto report;
 InitCommonControls();out[20]=init(good);out[21]=info(0,PROGRESS,&wc);
 H h=create(0,PROGRESS,L"Independent text",0x10000000,166,114,414,256,0,0,0,0);
 out[22]=!!h;if(!h)goto report;
 H dc=get(h);out[23]=!!dc;if(!dc)goto report;
 U k=fresh*8,fg=0xf0f0b0|(seed[k]%64),under=0x201010|((seed[k+1]%16)<<8),bk=0x874732;
 line[10]=plain[10]='0'+seed[k+2]%10;line[11]=plain[11]='0'+seed[k+3]%10;
 if(fresh)line[0]=plain[0]='B';
 H brush=solid(under);
 Rect whole={0,0,412,215},center={61,82,341,122};
 out[24]=!!brush;out[25]=fill(dc,&whole,brush);out[26]=del(brush);
 out[27]=text(dc,fg);out[28]=back(dc,bk);out[29]=mode(dc,1);
 SetLastError(0);out[30]=mode(dc,7);out[31]=GetLastError();out[32]=mode(dc,1);
 pack.left=0x2987;pack.right=0x1135;pack.rc=(Rect){7,9,301,61};
 out[33]=extent(dc,line,12,&pack.sz);out[34]=pack.sz.w;out[35]=pack.sz.h;
 out[36]=draw(dc,line,-1,&pack.rc,0xc20);out[37]=pack.rc.l;out[38]=pack.rc.t;out[39]=pack.rc.r;out[40]=pack.rc.b;
 out[41]=pack.left==0x2987&&pack.right==0x1135;
 Sleep(3500);
 out[42]=emit(dc,23,11,line,12);
 out[43]=mode(dc,2);out[44]=emit(dc,23,48,line,12);out[45]=mode(dc,1);
 out[46]=draw(dc,line,12,&center,0x825);out[47]=center.l;out[48]=center.t;out[49]=center.r;out[50]=center.b;
 Rect clipped={23,135,23+pack.sz.w/2,135+pack.sz.h/2};
 out[51]=draw(dc,line,-1,&clipped,0x820);
 out[52]=emit(dc,23,177,plain,12);
 out[53]=text(dc,under);out[54]=back(dc,under);
 SetLastError(0);out[55]=draw(dc,line,-2,&center,0x820);out[56]=GetLastError();
 SetLastError(0);out[57]=extent(dc,line,12,0);out[58]=GetLastError();
 Sleep(5400);
 out[59]=release(h,dc);
 out[60]=emit(dc,144,177,line,12);out[61]=text(dc,fg);out[62]=back(dc,bk);
 out[63]=draw(dc,line,12,&center,0x825);out[64]=extent(dc,line,12,&pack.sz);out[65]=mode(dc,1);
 out[66]=destroy(h);
report:
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
