/* Independent PE32 fixture. No Windows headers or C runtime. */
typedef unsigned U;
typedef unsigned short W;
typedef void *H;
#define API __declspec(dllimport) __stdcall
API H LoadLibraryA(const char*);
API H GetProcAddress(H,const char*);
__declspec(noreturn) API void ExitProcess(U);
typedef int (__stdcall *Convert)(U,U,const char*,int,W*,int);
typedef U (__stdcall *LastError)(void);
/* Latin capital A, e acute, euro sign, U+1F680, exclamation mark, NUL */
static const char input[]="A\xc3\xa9\xe2\x82\xac\xf0\x9f\x9a\x80!";
static W out[]={0xbad,0xbad,0xbad,0xbad,0xbad,0xbad,0xbad,0xbad,0xbad};
void entry(void){
    H dll=LoadLibraryA("KERNEL32.DLL");
    if(!dll)ExitProcess(201);
    Convert convert=(Convert)GetProcAddress(dll,"MultiByteToWideChar");
    LastError error=(LastError)GetProcAddress(dll,"GetLastError");
    if(!convert||!error)ExitProcess(202);
    int needed=convert(65001,0,input,-1,0,0);
    if(needed!=7)ExitProcess(203);
    if(convert(65001,0,input,-1,out+1,needed-1)!=0)ExitProcess(204);
    if(error()!=122)ExitProcess(205);
    if(out[0]!=0xbad||out[7]!=0xbad||out[8]!=0xbad)ExitProcess(206);
    if(convert(65001,0,input,-1,out+1,needed)!=7)ExitProcess(207);
    if(out[0]!=0xbad||out[8]!=0xbad)ExitProcess(208);
    if(out[1]!=0x41||out[2]!=0xe9||out[3]!=0x20ac)ExitProcess(209);
    if(out[4]!=0xd83d||out[5]!=0xde80)ExitProcess(210);
    if(out[6]!=0x21||out[7]!=0)ExitProcess(211);
    ExitProcess(RESULT);
}
