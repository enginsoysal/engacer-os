/* X31 freestanding guest programs. child gets the challenge only via the registry. */
typedef unsigned U;
typedef unsigned char B;
typedef unsigned short W;
typedef void *H;
#define API __declspec(dllimport) __stdcall
API void ExitProcess(U);
API U GetCurrentProcessId(void);
API H CreateFileW(const W*,U,U,void*,U,U,H);
API int WriteFile(H,const void*,U,U*,void*);
API int CloseHandle(H);
API H GetStdHandle(int);
API int RegOpenKeyExW(H,const W*,U,U,H*);
API int RegQueryValueExW(H,const W*,U*,U*,B*,U*);
API int RegCreateKeyExW(H,const W*,U,W*,U,U,void*,H*,U*);
API int RegSetValueExW(H,const W*,U,U,const B*,U);
API int RegCloseKey(H);
#define USER ((H)(__INTPTR_TYPE__)(int)0x80000001u)
#define KEY L"Software\\Field"
static void save(const W *path,const void *data,U length){
    H f=CreateFileW(path,0x40000000u,0,0,2,128,0);
    U n=0;
    if(f==(H)-1) ExitProcess(201);
    if(!WriteFile(f,data,length,&n,0)||n!=length) ExitProcess(202);
    if(!CloseHandle(f)) ExitProcess(203);
}
#ifdef _WIN64
API const W* GetCommandLineW(void);
static struct {U bits,pid,stage;B value[16],output[16];} rec;
void entry(void){
    rec.bits=8*sizeof(H);
    rec.pid=GetCurrentProcessId();
    const W*cmd=GetCommandLineW();
    if(!cmd)ExitProcess(204);
    for(U i=0;cmd[i];i++)if(cmd[i]=='-'&&cmd[i+1]=='-')rec.stage=1;
    H reg=0;
    if(RegOpenKeyExW(USER,KEY,0,1,&reg))ExitProcess(205);
    U size=16,type=0;
    if(RegQueryValueExW(reg,L"Data",0,&type,rec.value,&size)||type!=3||size!=16)ExitProcess(206);
    if(RegCloseKey(reg))ExitProcess(207);
    char message[]="Output 00000000000000000000000000000000\r\n";
    for(U i=0;i<16;++i){
        B b=rec.value[15-i]^(B)(i*13+rec.stage+rec.pid);
        rec.output[i]=b;
        message[7+2*i]="0123456789abcdef"[b>>4];
        message[8+2*i]="0123456789abcdef"[b&15];
    }
    save(rec.stage?L"C:\\response.bin":L"C:\\Users\\Owner\\Documents\\result.bin",&rec,sizeof(rec));
    U n=0;
    if(!rec.stage&&(!WriteFile(GetStdHandle(-11),message,sizeof(message)-1,&n,0)||n!=sizeof(message)-1))ExitProcess(208);
    ExitProcess(0);
}
#else
#include "payload.h"
typedef struct {U size; H reserved,desktop,title; U x,y,w,h,cols,rows,fill,flags;
    W show,bytes; H data,input,output,error;} Start;
typedef struct {H process,thread; U pid,tid;} Process;
_Static_assert(sizeof(Start)==68,"startup");
API int CreateProcessW(const W*,W*,void*,void*,int,U,void*,const W*,Start*,Process*);
API U WaitForSingleObject(H,U);
API int GetExitCodeProcess(H,U*);
API U GetLastError(void);
API H CreateEventW(void*,int,int,const W*);
static Start s;
static Process p;
static W cmd[]=L"C:\\Demo.exe --stage";
static struct {U bits,pid,created,error,handles,cpid,tid,wait,got,code,closed;} rec;
void entry(void){
    rec.bits=8*sizeof(H);
    rec.pid=GetCurrentProcessId();
    save(L"C:\\Demo.exe",payload,sizeof(payload));
    H reg=0;
    U disposition=0;
    if(RegCreateKeyExW(USER,KEY,0,0,0,3,0,&reg,&disposition))ExitProcess(210);
    if(RegSetValueExW(reg,L"Data",0,3,challenge,sizeof(challenge)))ExitProcess(211);
    if(RegCloseKey(reg))ExitProcess(212);
    s.size=sizeof(s);
    rec.created=CreateProcessW(0,cmd,0,0,0,0,0,0,&s,&p);
    if(!rec.created) rec.error=GetLastError();
    rec.handles=(!!p.process)+2*(!!p.thread);
    rec.cpid=p.pid;
    rec.tid=p.tid;
    if(rec.created){
        rec.wait=WaitForSingleObject(p.process,30000);
        rec.got=GetExitCodeProcess(p.process,&rec.code);
        rec.closed=!!CloseHandle(p.thread);
        rec.closed+=2*(!!CloseHandle(p.process));
    }
    save(L"C:\\parent.bin",&rec,sizeof(rec));
    if(!rec.created||rec.handles!=3||!rec.got||rec.wait||rec.closed!=3||rec.code)ExitProcess(213);
    H timer=CreateEventW(0,1,0,0);
    if(!timer)ExitProcess(214);
    if(WaitForSingleObject(timer,DELAY)!=258||!CloseHandle(timer))ExitProcess(215);
    ExitProcess(0);
}
#endif
