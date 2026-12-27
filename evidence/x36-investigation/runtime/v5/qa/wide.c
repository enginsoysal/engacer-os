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
#else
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
    if(!convert||!error)ExitProcess(202);
#endif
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
    if(convert(65001,0,invalid,2,0,0,0,0)!=0||error()!=1113)ExitProcess(213);
    if(convert(1252,0x400,legacy,4,cp+1,4,"!",replacement+1)!=4)ExitProcess(214);
    if(cp[0]!='%'||cp[5]!='%'||cp[1]!=(char)0x80||cp[2]!=(char)0xe9||cp[3]!='!'||cp[4]!=0)ExitProcess(215);
    if(replacement[0]!=77||replacement[1]!=1||replacement[2]!=88)ExitProcess(216);
    ExitProcess(RESULT);
}
