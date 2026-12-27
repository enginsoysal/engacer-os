/* Independent PE32 fixture with two call paths. */
typedef unsigned U;
typedef unsigned short W;
typedef void *H;
#define API __declspec(dllimport) __stdcall
__declspec(noreturn) API void ExitProcess(U);
#ifdef DYNAMIC
API H LoadLibraryA(const char*);
API H GetProcAddress(H,const char*);
typedef int (__stdcall *Convert)(U,U,const W*,int,char*,int,const char*,int*);
typedef U (__stdcall *LastError)(void);
typedef U (__stdcall *Query)(void);
typedef void (__stdcall *Switch)(void);
typedef void (__stdcall *Set)(U);
#else
API void SetFileApisToOEM(void);
API void SetLastError(U);
API U AreFileApisANSI(void);
API U GetCurrentProcessId(void);
API U GetCurrentThreadId(void);
API U GetACP(void);
API U GetOEMCP(void);
API U GetTickCount(void);
API int WideCharToMultiByte(U,U,const W*,int,char*,int,const char*,int*);
API U GetLastError(void);
#define convert WideCharToMultiByte
#define error GetLastError
#endif
static const W input[]={0x41,0xe9,0x20ac,0xd83d,0xde80,0x21,0};
static const W invalid[]={0xd800,0x41,0};
static const W legacy[]={0x20ac,0xe9,0x4e2d,0};
static char out[]="%%%%%%%%%%%%%";
static char cp[]="%%%%%%";
static int replacement[]={77,0,88};
void entry(void){
#ifdef DYNAMIC
    H dll=LoadLibraryA("KERNEL32.DLL");
    if(!dll)ExitProcess(201);
    Convert convert=(Convert)GetProcAddress(dll,"WideCharToMultiByte");
    LastError error=(LastError)GetProcAddress(dll,"GetLastError");
    Switch SetFileApisToOEM=(Switch)GetProcAddress(dll,"SetFileApisToOEM");
    if(!SetFileApisToOEM)ExitProcess(220);
    Set SetLastError=(Set)GetProcAddress(dll,"SetLastError");
    if(!SetLastError)ExitProcess(220);
    Query AreFileApisANSI=(Query)GetProcAddress(dll,"AreFileApisANSI");
    if(!AreFileApisANSI)ExitProcess(220);
    Query GetCurrentProcessId=(Query)GetProcAddress(dll,"GetCurrentProcessId");
    if(!GetCurrentProcessId)ExitProcess(220);
    Query GetCurrentThreadId=(Query)GetProcAddress(dll,"GetCurrentThreadId");
    if(!GetCurrentThreadId)ExitProcess(220);
    Query GetACP=(Query)GetProcAddress(dll,"GetACP");
    if(!GetACP)ExitProcess(220);
    Query GetOEMCP=(Query)GetProcAddress(dll,"GetOEMCP");
    if(!GetOEMCP)ExitProcess(220);
    Query GetTickCount=(Query)GetProcAddress(dll,"GetTickCount");
    if(!GetTickCount)ExitProcess(220);
    if(!convert||!error)ExitProcess(202);
#endif
    U pid=GetCurrentProcessId(),tid=GetCurrentThreadId(),start=GetTickCount();
    if(!pid||!tid||!start)ExitProcess(221);
    if(!AreFileApisANSI())ExitProcess(222);
    SetFileApisToOEM();
    if(AreFileApisANSI())ExitProcess(223);
    if(GetACP()!=65001||GetOEMCP()!=65001)ExitProcess(224);
    U marker=(start^pid^RESULT)|0x20000000u;
    SetLastError(marker);
    if(error()!=marker)ExitProcess(225);
    SetLastError(RESULT);
    if(error()!=RESULT)ExitProcess(226);
    int needed=convert(65001,0,input,-1,0,0,0,0);
    if(needed!=12)ExitProcess(203);
    out[13]='%';
    if(convert(65001,0,input,-1,out+1,needed-1,0,0)!=0)ExitProcess(204);
    if(error()!=122)ExitProcess(205);
    if(out[0]!='%'||out[12]!='%'||out[13]!='%')ExitProcess(206);
    if(convert(65001,0,input,-1,out+1,needed,0,0)!=12)ExitProcess(207);
    if(out[0]!='%'||out[13]!='%')ExitProcess(208);
    if(out[1]!=0x41||out[2]!=(char)0xc3||out[3]!=(char)0xa9)ExitProcess(209);
    if(out[4]!=(char)0xe2||out[5]!=(char)0x82||out[6]!=(char)0xac)ExitProcess(210);
    if(out[7]!=(char)0xf0||out[8]!=(char)0x9f||out[9]!=(char)0x9a||out[10]!=(char)0x80)ExitProcess(211);
    if(out[11]!=0x21||out[12]!=0)ExitProcess(212);
    if(convert(65001,0,invalid,2,0,0,0,0)!=4)ExitProcess(227);
    if(convert(65001,0,invalid,2,cp+1,4,0,0)!=4)ExitProcess(228);
    if(cp[0]!='%'||cp[5]!='%'||cp[1]!=(char)0xef||cp[2]!=(char)0xbf||cp[3]!=(char)0xbd||cp[4]!=0x41)ExitProcess(229);
    if(convert(65001,0x80,invalid,2,0,0,0,0)!=0||error()!=1113)ExitProcess(213);
    if(convert(1252,0x400,legacy,4,cp+1,4,"!",replacement+1)!=4)ExitProcess(214);
    if(cp[0]!='%'||cp[5]!='%'||cp[1]!=(char)0x80||cp[2]!=(char)0xe9||cp[3]!='!'||cp[4]!=0)ExitProcess(215);
    if(replacement[0]!=77||replacement[1]!=1||replacement[2]!=88)ExitProcess(216);
    if(pid!=GetCurrentProcessId()||tid!=GetCurrentThreadId()||AreFileApisANSI())ExitProcess(230);
    U tick=GetTickCount();
    for(U i=0;i<512&&tick==start;++i)tick=GetTickCount();
    if(!tick || tick<=start || tick-start>30000)ExitProcess(231);
    ExitProcess(RESULT+pid);
}
