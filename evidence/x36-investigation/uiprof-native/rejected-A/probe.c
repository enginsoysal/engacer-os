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

typedef W (__stdcall *Lang)(void);
typedef U (__stdcall *Admin)(void);
typedef H (__stdcall *Current)(void);
typedef U (__stdcall *Open)(H,U,H*);
typedef U (__stdcall *InfoFn)(H,U,U*,U,U*);
static U out[96];static U *volatile anchor=out;static B seed[128];
static H info[32];
void entry(void){
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1,n=0;
 if(fresh)CloseHandle(old);
 H f=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);
 if(!ReadFile(f,seed,128,&n,0)||n!=128||!CloseHandle(f))ExitProcess(81);

 H k32=LoadLibraryA("KERNEL32.dll");
 H shell=LoadLibraryA("SHELL32.dll"),adv=LoadLibraryA("ADVAPI32.dll");
 Lang lang=(Lang)GetProcAddress(k32,"GetUserDefaultUILanguage");
 Admin admin=(Admin)GetProcAddress(shell,"IsUserAnAdmin");
 Admin bynum=(Admin)GetProcAddress(shell,(const char*)680);
 Current current=(Current)GetProcAddress(k32,"GetCurrentProcess");
 Open open=(Open)GetProcAddress(adv,"OpenProcessToken");
 InfoFn query=(InfoFn)GetProcAddress(adv,"GetTokenInformation");
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();out[2]=fresh;
 out[3]=GetProcAddress(k32,"DefinitelyAbsentQA")==0;out[4]=GetLastError();
 out[5]=!!lang;out[6]=!!admin;out[7]=!!bynum;out[8]=!!current;out[9]=!!open;out[10]=!!query;
 InitCommonControls();
 SetLastError(0);out[11]=!!GetProcAddress(shell,(const char*)65534);out[12]=GetLastError();
 SetLastError(0);out[13]=!!GetProcAddress(shell,"IsUserAnAdminQA");out[14]=GetLastError();
 if(!lang||!admin||!bynum||!current||!open||!query)goto report;
 out[15]=lang();out[16]=admin();out[17]=bynum();out[18]=bynum==admin;
 H token=0;out[19]=open(current(),8,&token);out[20]=!!token;
 out[22]=~0u;out[21]=query(token,3,out+22,4,out+23);
 out[24]=query(token,8,out+25,4,out+26);
 out[27]=query(token,1,(U*)info,sizeof(info),out+28);
 if(out[27]&&info[0]>=(H)info&&info[0]+28<=(H)info+sizeof(info)){
    out[29]=(U)(info[0]-(H)info);
    for(U i=0;i<7;i++)out[30+i]=((U*)info[0])[i];
 }
 out[37]=CloseHandle(token);
 SetLastError(0);out[38]=query(token,3,out+39,4,out+40);out[41]=GetLastError();
 for(U i=0;i<8;i++){
   U sel=(seed[i+8*fresh]+i+fresh)%2;
   out[42+i]=sel?bynum():admin();
   out[50+i]=lang()^seed[i+8*fresh];
 }
report:
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
