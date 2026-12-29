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

typedef U (__stdcall *Measure)(H,int*);
typedef U (__stdcall *Enable)(H,int);
typedef U (__stdcall *Set)(H,const W*);
typedef U (__stdcall *Get)(H,W*,int);
static U out[160];static U *volatile anchor=out;static B seed[128];
static Class wc;
static W title[]=L"Title \u00c9 00000000";
static U good[]={8,32};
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
 Measure client=(Measure)GetProcAddress(user,"GetClientRect");
 Measure outer=(Measure)GetProcAddress(user,"GetWindowRect");
 Measure screen=(Measure)GetProcAddress(user,"ClientToScreen");
 Measure local=(Measure)GetProcAddress(user,"ScreenToClient");
 Window valid=(Window)GetProcAddress(user,"IsWindow");
 Window visible=(Window)GetProcAddress(user,"IsWindowVisible");
 Window enabled=(Window)GetProcAddress(user,"IsWindowEnabled");
 Enable enable=(Enable)GetProcAddress(user,"EnableWindow");
 Set set=(Set)GetProcAddress(user,"SetWindowTextW");
 Get get=(Get)GetProcAddress(user,"GetWindowTextW");
 Window length=(Window)GetProcAddress(user,"GetWindowTextLengthW");
#if defined(_WIN64)
 Window update=(Window)GetProcAddress(user,"UpdateWindow");
 if(!update)ExitProcess(85);
#endif
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();out[2]=fresh;
 out[3]=GetProcAddress(user,"DefinitelyAbsentQA")==0;out[4]=GetLastError();
 out[5]=!!init;out[6]=!!info;out[7]=!!create;out[8]=!!send;out[9]=!!destroy;
 out[10]=!!client;out[11]=!!outer;out[12]=!!screen;out[13]=!!local;out[14]=!!valid;
 out[15]=!!visible;out[16]=!!enabled;out[17]=!!enable;out[18]=!!set;out[19]=!!get;out[20]=!!length;
 for(U i=5;i<=20;i++)if(!out[i])goto report;
 InitCommonControls();out[21]=init(good);out[22]=info(0,PROGRESS,&wc);
 U x=146+seed[fresh*4]%92,y=101+seed[fresh*4+1]%70,width=422+seed[fresh*4+2]%83,height=222+seed[fresh*4+3]%64;
 for(U j=0;j<4;j++){U b=seed[fresh*4+j];title[8+2*j]=L"0123456789abcdef"[b>>4];title[9+2*j]=L"0123456789abcdef"[b&15];}
 H h=create(0,PROGRESS,L"QA",0x10000000,x,y,width,height,0,0,0,0);
 H hidden=create(0,PROGRESS,L"Hidden probe",0,x+240,y+145,377,229,0,0,0,0);
 out[23]=!!h;out[24]=!!hidden;out[25]=h!=hidden;if(!h||!hidden)goto report;
 out[26]=valid(h);out[27]=visible(h);out[28]=enabled(h);
 out[29]=valid(hidden);out[30]=visible(hidden);out[31]=enabled(hidden);
 out[32]=client(h,(int*)(out+33));out[37]=outer(h,(int*)(out+38));
 out[43]=13;out[44]=(U)-7;
 out[42]=screen(h,(int*)(out+43));
 out[46]=out[43];out[47]=out[44];out[45]=local(h,(int*)(out+46));
 SetLastError(0);out[48]=client(h,0);out[49]=GetLastError();
 SetLastError(0);out[50]=outer(h,0);out[51]=GetLastError();
 SetLastError(0);out[52]=screen(h,0);out[53]=GetLastError();
 SetLastError(0);out[54]=local(h,0);out[55]=GetLastError();
 out[56]=enable(h,0);out[57]=enabled(h);out[58]=enable(h,0);out[59]=enabled(h);
 out[60]=enabled(hidden);out[61]=enable(h,1);out[62]=enabled(h);out[63]=enable(h,1);
 out[64]=length(h);out[65]=get(h,(W*)(out+96),8);
 out[66]=(U)send(h,0x402,37,0);out[67]=(U)send(h,0x408,0,0);
#if defined(_WIN64)
 out[68]=update(h);
#endif
 Sleep(4200);
 out[69]=set(h,title);
 for(U j=0;j<16;j++)title[j]='Z';
 out[70]=length(h);out[71]=get(h,(W*)(out+100),32);
 out[118]=0x8614bcad;out[119]=0x8744ab72;
 out[72]=get(h,(W*)(out+116),4);
 out[73]=length(hidden);out[74]=get(hidden,(W*)(out+120),32);
 Sleep(5200);
 out[75]=set(h,L"QA");out[76]=length(h);out[77]=get(h,(W*)(out+136),8);
 Sleep(4200);
 out[78]=destroy(hidden);out[79]=valid(hidden);out[80]=visible(hidden);out[81]=valid(h);
 out[82]=destroy(h);out[83]=valid(h);out[84]=visible(h);
 SetLastError(0);out[85]=client(h,(int*)(out+150));out[86]=GetLastError();
 SetLastError(0);out[87]=outer(h,(int*)(out+150));out[88]=GetLastError();
 SetLastError(0);out[89]=destroy(h);out[90]=GetLastError();
report:
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
