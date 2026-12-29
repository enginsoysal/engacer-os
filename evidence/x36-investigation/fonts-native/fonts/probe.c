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
typedef struct {int height,width,esc,orientation,weight; B italic,underline,strike,charset,outprec,clip,quality,family; W face[32];} Font;
_Static_assert(sizeof(Font)==92 && __builtin_offsetof(Font,face)==28,"LOGFONTW");
typedef H (__stdcall *Make)(const Font*);
typedef H (__stdcall *Select)(H,H);
typedef H (__stdcall *Current)(H,U);
static Font lf;
static U out[112];static U *volatile anchor=out;static B seed[128];
static Class wc;
static U good[]={8,32};
static W line[]=L"QA & \u00e9x Z 99";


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
 Make make=(Make)GetProcAddress(gdi,"CreateFontIndirectW");
 Select select=(Select)GetProcAddress(gdi,"SelectObject");
 Current current=(Current)GetProcAddress(gdi,"GetCurrentObject");
 Extent extent=(Extent)GetProcAddress(gdi,"GetTextExtentPoint32W");
 Emit emit=(Emit)GetProcAddress(gdi,"TextOutW");
 Set text=(Set)GetProcAddress(gdi,"SetTextColor"),back=(Set)GetProcAddress(gdi,"SetBkColor"),mode=(Set)GetProcAddress(gdi,"SetBkMode");
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();out[2]=fresh;
 out[3]=GetProcAddress(user,"DefinitelyAbsentQA")==0;out[4]=GetLastError();
 out[5]=!!init;out[6]=!!info;out[7]=!!create;out[8]=!!destroy;out[9]=!!get;out[10]=!!release;
 out[11]=!!fill;out[12]=!!solid;out[13]=!!del;out[14]=(make&&select&&current);out[15]=!!extent;out[16]=!!emit;
 out[17]=!!text;out[18]=!!back;out[19]=!!mode;
 for(U i=5;i<20;i++)if(!out[i])goto report;
 InitCommonControls();out[20]=init(good);out[21]=info(0,PROGRESS,&wc);
 H h=create(0,PROGRESS,L"Independent text",0x10000000,166,114,414,256,0,0,0,0);
 out[22]=!!h;if(!h)goto report;
 H dc=get(h);out[23]=!!dc;if(!dc)goto report;
 U k=fresh*8,fg=0xf0f0b0|(seed[k]%64),under=0x201010|((seed[k+1]%16)<<8),bk=0x874732;
 line[10]='0'+seed[k+2]%10;line[11]='0'+seed[k+3]%10;
 if(fresh)line[0]='B';
 H brush=solid(under);
 Rect whole={0,0,412,215};
 out[24]=!!brush;out[25]=fill(dc,&whole,brush);out[26]=del(brush);

 H second=get(h);out[27]=!!second&&second!=dc;if(!out[27])goto report;
 H base=current(dc,6),base2=current(second,6);
 out[28]=!!base;out[29]=!!base2;
 out[30]=text(dc,fg);out[31]=back(dc,bk);out[32]=mode(dc,2);
 out[33]=text(second,fg);out[34]=back(second,bk);out[35]=mode(second,2);
 lf.charset=1;lf.height=-14;lf.weight=1100;
 SetLastError(0);out[36]=!!make(&lf);out[37]=GetLastError();
 lf.weight=400;lf.italic=1;
 SetLastError(0);out[38]=!!make(&lf);out[39]=GetLastError();
 lf.italic=0;
 H small=make(&lf);lf.height=-28;H big=make(&lf);
 out[40]=!!small;out[41]=!!big&&small!=big;
 lf.height=-43;lf.weight=9999;
 out[42]=select(dc,small)==base;out[43]=current(dc,6)==small;
 out[44]=current(second,6)==base2;
 out[45]=select(second,big)==base2;out[46]=current(second,6)==big;
 out[47]=current(dc,6)==small;
 SetLastError(0);out[48]=del(small);out[49]=GetLastError();
 Sleep(4200);
 for(U step=0;step<3;step++){
    U *r=out+50+step*12;
    H aa=step==0?small:step==1?big:base,bb=step==0?big:step==1?small:base2;
    if(step>0){
      r[0]=select(dc,aa)==(step==1?small:big);
      r[1]=select(second,bb)==(step==1?big:small);
    }else{r[0]=current(dc,6)==small;r[1]=current(second,6)==big;}
    r[2]=current(dc,6)==aa;r[3]=current(second,6)==bb;
    for(U t=0;t<2;t++){
      H active=t?second:dc;
      Size z={0,0};U *dst=r+4+t*4;
      dst[0]=extent(active,line,12,&z);dst[1]=(U)z.w;dst[2]=(U)z.h;
      dst[3]=emit(active,21,6+36*(step*2+t),line,12);
    }
 }
 out[86]=del(small);
 SetLastError(0);out[87]=!!select(dc,small);out[88]=GetLastError();
 out[89]=current(dc,6)==base;
 out[90]=select(second,big)==base2;
 SetLastError(0);out[91]=del(big);out[92]=GetLastError();
 out[93]=release(h,second);
 SetLastError(0);out[94]=!!current(second,6);out[95]=GetLastError();
 SetLastError(0);out[96]=!!select(second,big);out[97]=GetLastError();
 out[98]=del(big);
 out[99]=release(h,dc);
 Sleep(5300);
 out[100]=destroy(h);
report:
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
