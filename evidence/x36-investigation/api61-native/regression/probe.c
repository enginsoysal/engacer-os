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

typedef H (__stdcall *Load)(const W*,H,U);
typedef H (__stdcall *Get)(const W*);
typedef U (__stdcall *Free)(H);
typedef U (__cdecl *Calc)(U,U);

typedef H (__stdcall *Ansi)(const char*);
typedef U (__stdcall *PathA)(H,char*,U);
typedef U (__stdcall *PathW)(H,W*,U);
typedef U (__stdcall *CreateDir)(const W*,H);
typedef U (__stdcall *Remove)(const W*);
typedef U (__stdcall *Copy)(const W*,const W*,U);
#define BASE L"C:\\Users\\Owner\\AppData\\Temp\\kit"
#define NAME BASE L"\\TraceQA.dll"
#define ANAME "C:\\Users\\Owner\\AppData\\Temp\\kit\\TraceQA.dll"
static U out[300];static U *volatile anchor=out;static B seed[128];
static W own[300];
void entry(void){
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1,n=0;
 if(fresh)CloseHandle(old);
 H f=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);
 if(!ReadFile(f,seed,128,&n,0)||n!=128||!CloseHandle(f))ExitProcess(81);

 H k32=LoadLibraryA("KERNEL32.dll");

 Load load=(Load)GetProcAddress(k32,"LoadLibraryExW");
 Free release=(Free)GetProcAddress(k32,"FreeLibrary");
 Get get=(Get)GetProcAddress(k32,"GetModuleHandleW");
 Ansi narrow=(Ansi)GetProcAddress(k32,"GetModuleHandleA");
 PathW wide=(PathW)GetProcAddress(k32,"GetModuleFileNameW");
 PathA ansi=(PathA)GetProcAddress(k32,"GetModuleFileNameA");
 CreateDir mkdir=(CreateDir)GetProcAddress(k32,"CreateDirectoryW");
 Remove rmdir=(Remove)GetProcAddress(k32,"RemoveDirectoryW");
 Copy cp=(Copy)GetProcAddress(k32,"CopyFileW");
 Remove del=(Remove)GetProcAddress(k32,"DeleteFileW");
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();out[2]=fresh;
 out[3]=GetProcAddress(k32,"DefinitelyAbsentQA")==0;out[4]=GetLastError();
 if(!load||!get||!narrow||!release||!wide||!ansi||!mkdir||!rmdir||!cp||!del)goto report;
 InitCommonControls();
 U len=wide(0,own,290);
 while(len>0 && own[len-1]!='\\' && own[len-1]!='/')--len;
 if(!len)goto report;
 for(U i=0;i<9;i++)own[len+i]=L"leaf.dll"[i];
 out[5]=!get(NAME);out[6]=!narrow(ANAME);
 SetLastError(0);out[7]=mkdir(BASE,0);out[8]=out[7]?0:GetLastError();
 SetLastError(0);out[9]=cp(own,NAME,1);out[10]=out[9]?0:GetLastError();
 SetLastError(0);H x=load(NAME,0,8);out[11]=!!x;out[12]=x?0:GetLastError();
 if(!x)goto report;
 out[13]=get(NAME)==x;out[14]=narrow(ANAME)==x;
 out[15]=get(L"TrAcEqA.DLL")==x;out[16]=narrow("TRACEqa.dll")==x;
 out[17]=get(L"c:\\USERS\\owner\\appdata\\TEMP\\kit\\traceQA.dll")==x;
 SetLastError(0);out[18]=!!get(L"C:\\Users\\Owner\\AppData\\Temp\\other\\TraceQA.dll");out[19]=GetLastError();
 SetLastError(0);out[20]=!!narrow("C:\\Users\\Other\\AppData\\Temp\\kit\\TraceQA.dll");out[21]=GetLastError();
 out[22]=wide(x,(W*)(out+64),260);out[23]=ansi(x,(char*)(out+195),260);
 Calc fn=(Calc)GetProcAddress(x,"Leaf");
 out[24]=!!fn;
 U *v=(U*)(seed+64*fresh);
 for(U j=0;fn && j<8;j++)out[25+j]=fn(v[j*2],v[j*2+1]);
 out[33]=release(x);out[34]=!get(NAME);out[35]=!narrow(ANAME);out[36]=!get(L"TraceQA.dll");
 x=load(L"leaf.dll",0,0x200);
 out[37]=!!x;out[38]=x && get(own)==x;out[39]=x && release(x);out[40]=!get(own);
 if(fresh){out[41]=del(NAME);out[42]=rmdir(BASE);}
report:
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
