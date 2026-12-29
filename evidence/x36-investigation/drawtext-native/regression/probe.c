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
typedef struct {H dc;U erase;Rect area;U restore,increment;B reserved[32];} Paint;
typedef struct {U style,color;H hatch;} Brush;
_Static_assert(sizeof(Paint)==(sizeof(H)==4?64:72),"PAINTSTRUCT");
typedef H (__stdcall *Begin)(H,Paint*);
typedef U (__stdcall *End)(H,const Paint*);
typedef U (__stdcall *Invalidate)(H,const Rect*,U);
typedef U (__stdcall *Validate)(H,const Rect*);
typedef U (__stdcall *Update)(H,Rect*,U);
typedef U (__stdcall *Fill)(H,const Rect*,H);
typedef U (__stdcall *Color)(int);
typedef H (__stdcall *Solid)(U);
typedef H (__stdcall *Indirect)(const Brush*);
static U out[160];static U *volatile anchor=out;static B seed[128];
static Class wc;
static U good[]={8,32};
static struct {U before[2];Paint p;U after[2];} box;
static void check_paint(U i,H dc){
 out[i]=!!dc;out[i+1]=dc==box.p.dc;out[i+2]=box.p.erase;out[i+3]=box.p.area.l;out[i+4]=box.p.area.t;out[i+5]=box.p.area.r;out[i+6]=box.p.area.b;
 out[i+7]=(box.before[0]==0xab5476a3&&box.before[1]==0x361704e1&&box.after[0]==0xccec2218&&box.after[1]==0x976bd588);
}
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
 Window destroy=(Window)GetProcAddress(user,"DestroyWindow");
 Begin begin=(Begin)GetProcAddress(user,"BeginPaint");
 End end=(End)GetProcAddress(user,"EndPaint");
 Invalidate invalidate=(Invalidate)GetProcAddress(user,"InvalidateRect");
 Validate validate=(Validate)GetProcAddress(user,"ValidateRect");
 Update update=(Update)GetProcAddress(user,"GetUpdateRect");
 Fill fill=(Fill)GetProcAddress(user,"FillRect");
 Color color=(Color)GetProcAddress(user,"GetSysColor");
 Solid solid=(Solid)GetProcAddress(gdi,"CreateSolidBrush");
 Indirect indirect=(Indirect)GetProcAddress(gdi,"CreateBrushIndirect");
 Window del=(Window)GetProcAddress(gdi,"DeleteObject");
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();out[2]=fresh;
 out[3]=GetProcAddress(user,"DefinitelyAbsentQA")==0;out[4]=GetLastError();
 out[5]=!!init;out[6]=!!info;out[7]=!!create;out[8]=!!send;out[9]=!!destroy;
 out[10]=!!begin;out[11]=!!end;out[12]=!!invalidate;out[13]=!!validate;out[14]=!!update;
 out[15]=!!fill;out[16]=!!color;out[17]=!!solid;out[18]=!!indirect;out[19]=!!del;
 for(U i=5;i<20;i++)if(!out[i])goto report;
 InitCommonControls();out[20]=init(good);out[21]=info(0,PROGRESS,&wc);
 H h=create(0,PROGRESS,L"Independent paint",0x10000000,166,114,414,256,0,0,0,0);
 H owner=create(0,PROGRESS,L"Other window",0,536,315,387,260,0,0,0,0);
 out[22]=!!h;out[23]=!!owner;out[24]=h!=owner;if(!h||!owner)goto report;
 out[25]=validate(h,0);out[26]=update(h,(Rect*)(out+27),0);
 out[31]=invalidate(h,0,1);out[32]=update(h,(Rect*)(out+33),0);
 U k=fresh*8;
 U c1=0x1000b0|(seed[k]<<8)|((seed[k+1]%16)<<16);
 U c2=0xb00010|(seed[k+2]<<8)|((seed[k+3]%16)<<16);
 U y=25+seed[k+4]%41,b=y+38+seed[k+5]%45,r=195+seed[k+6]%100;
 Brush spec={0,c2,0},bad={2,c1,0};
 Rect whole={0,0,412,215},a={-34,y,141,b},second={99,y,r,b},outside={436,200,459,245};
 box.before[0]=0xab5476a3;box.before[1]=0x361704e1;box.after[0]=0xccec2218;box.after[1]=0x976bd588;
 out[37]=color(5);out[38]=color(13);
 SetLastError(0);out[39]=!!indirect(&bad);out[40]=GetLastError();
 H first=solid(c1),next=indirect(&spec);spec.color=0;
 out[41]=!!first;out[42]=!!next;out[43]=first!=next;
 H dc=begin(h,&box.p);check_paint(44,dc);
 out[52]=update(h,(Rect*)(out+53),0);
 SetLastError(0);out[57]=end(owner,&box.p);out[58]=GetLastError();
 out[59]=fill(dc,&whole,first);
 out[60]=end(h,&box.p);SetLastError(0);out[61]=end(h,&box.p);out[62]=GetLastError();
 SetLastError(0);out[63]=fill(dc,&whole,next);out[64]=GetLastError();
 out[65]=del(first);SetLastError(0);out[66]=del(first);out[67]=GetLastError();
 Sleep(4200);
 out[68]=invalidate(h,&outside,0);out[69]=update(h,(Rect*)(out+70),0);
 out[74]=invalidate(h,&a,0);out[75]=update(h,(Rect*)(out+76),0);
 out[80]=invalidate(h,&second,0);out[81]=update(h,(Rect*)(out+82),0);
 dc=begin(h,&box.p);check_paint(86,dc);
 SetLastError(0);out[94]=fill(dc,&whole,first);out[95]=GetLastError();
 out[96]=fill(dc,&whole,next);out[97]=del(next);
 out[98]=end(h,&box.p);out[99]=update(h,(Rect*)(out+100),0);
 Sleep(5200);
 out[104]=invalidate(h,&second,1);out[105]=validate(h,&second);out[106]=update(h,(Rect*)(out+107),0);
 out[111]=(U)send(h,0x402,52,0);out[112]=invalidate(h,0,1);out[113]=(U)send(h,15,0,0);out[114]=update(h,(Rect*)(out+115),0);
 Sleep(4200);
 out[119]=destroy(owner);out[120]=destroy(h);SetLastError(0);out[121]=!!begin(h,&box.p);out[122]=GetLastError();
report:
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
