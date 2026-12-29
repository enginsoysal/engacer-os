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
typedef U (__stdcall *Enable)(H,U,U);
static U out[96];static U *volatile anchor=out;static B seed[128];
void entry(void){
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1,n=0;
 if(fresh)CloseHandle(old);
 H f=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);
 if(!ReadFile(f,seed,128,&n,0)||n!=128||!CloseHandle(f))ExitProcess(81);

 InitCommonControls();
 H user=LoadLibraryA("USER32.dll");
 NewMenu make=(NewMenu)GetProcAddress(user,"CreatePopupMenu");
 Window is=(Window)GetProcAddress(user,"IsMenu");
 Append add=(Append)GetProcAddress(user,"AppendMenuW");
 Count count=(Count)GetProcAddress(user,"GetMenuItemCount");
 Id id=(Id)GetProcAddress(user,"GetMenuItemID");
 Enable enable=(Enable)GetProcAddress(user,"EnableMenuItem");
 Window drop=(Window)GetProcAddress(user,"DestroyMenu");
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();out[2]=fresh;
 out[3]=GetProcAddress(user,"DefinitelyAbsentQA")==0;out[4]=GetLastError();
 out[5]=!!make;out[6]=!!is;out[7]=!!add;out[8]=!!count;out[9]=!!id;out[10]=!!enable;out[11]=!!drop;
 for(U i=5;i<=11;i++)if(!out[i])goto report;
 H a=make(),b=make(),c=make(),second=make(),sub=make();
 U j=fresh*4,first=200+seed[j],nested=500+seed[j+1],deep=800+seed[j+2],tail=1200+seed[j+3];
 out[12]=is(a);out[13]=is(b);out[14]=is(c);out[15]=is(second);out[16]=is(sub);
 out[17]=a!=b&&b!=c&&c!=a&&a!=second&&b!=sub&&sub!=second;
 out[18]=count(a);out[19]=count(b);out[20]=count(c);
 out[21]=add(c,0,deep,L"Export \u00e9");
 out[22]=add(c,0,tail,L"Finish");
 out[23]=add(b,0,nested,L"Open");
 out[24]=add(b,16,c,L"Tools");
 out[25]=add(a,16,b,L"Actions");
 out[26]=add(a,0,first,L"Options");
 out[27]=add(sub,0,deep,L"Independent command");
 out[28]=add(second,16,sub,L"Second");
 out[29]=count(a);out[30]=count(b);out[31]=count(c);out[32]=count(second);out[33]=count(sub);
 out[34]=id(a,0);out[35]=id(a,1);out[36]=id(b,0);out[37]=id(b,1);out[38]=id(c,0);out[39]=id(c,1);out[40]=id(c,2);out[41]=id(sub,0);
 out[42]=enable(a,deep,1);out[43]=enable(c,0,0x402);out[44]=enable(a,deep,0);out[45]=enable(c,0,0x400);
 out[46]=enable(second,deep,2);out[47]=enable(c,0,0x400);out[48]=enable(a,tail,1);
 out[49]=enable(c,1,0x400);out[50]=enable(a,0x7ffe,0);out[51]=enable(c,3,0x400);
 SetLastError(0);out[52]=add(c,16,a,L"cycle");out[53]=GetLastError();
 SetLastError(0);out[54]=add(a,16,a,L"self");out[55]=GetLastError();
 out[56]=count(c);out[57]=count(a);out[58]=id(c,1);
 if(out[52]||out[54])goto report;
 out[59]=drop(a);out[60]=is(a);out[61]=is(b);out[62]=is(c);
 SetLastError(0);out[63]=(U)count(c);out[64]=GetLastError();
 SetLastError(0);out[65]=drop(b);out[66]=GetLastError();
 out[67]=is(second);out[68]=is(sub);out[69]=count(second);out[70]=count(sub);
 out[71]=id(sub,0);out[72]=enable(second,deep,0);out[73]=enable(sub,0,0x400);
 out[74]=drop(second);out[75]=is(second);out[76]=is(sub);
 SetLastError(0);out[77]=(U)count(sub);out[78]=GetLastError();
 H last=make();out[79]=is(last);out[80]=count(last);out[81]=is(c);out[82]=drop(last);
report:
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
