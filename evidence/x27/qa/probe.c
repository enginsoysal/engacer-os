/* X27 guest probes. Only the parent knows the requested command and directory.
   The child obtains its exit code and nonce from the relative file. */
typedef unsigned U;
typedef unsigned short W;
typedef void *H;
#define API __declspec(dllimport) __stdcall
API void ExitProcess(U);
API U GetCurrentProcessId(void);
API U GetCurrentDirectoryW(U,W*);
API H CreateFileW(const W*,U,U,void*,U,U,H);
API int WriteFile(H,const void*,U,U*,void*);
API int CloseHandle(H);

static void save(const W *path,const void *data,U length){
    H f=CreateFileW(path,0x40000000u,0,0,1,128,0);
    U n=0;
    if(f==(H)-1) ExitProcess(201);
    if(!WriteFile(f,data,length,&n,0)||n!=length) ExitProcess(202);
    if(!CloseHandle(f)) ExitProcess(203);
}
#ifdef PARENT
#include "parameters.h"
typedef struct {U size; H reserved,desktop,title; U x,y,w,h,cols,rows,fill,flags;
    W show,bytes; H data,input,output,error;} Start;
typedef struct {H process,thread; U pid,tid;} Process;
_Static_assert(sizeof(Start)==(sizeof(H)==4?68:104),"startup");
API int CreateProcessW(const W*,W*,void*,void*,int,U,void*,const W*,Start*,Process*);
API U WaitForSingleObject(H,U);
API int GetExitCodeProcess(H,U*);
API U GetLastError(void);
API H GetStdHandle(int);
static Start s;
static Process p;
static struct {U bits,pid,created,error,handles,cpid,tid,wait,got,code,closed,missing,reason,stale;
               W cwd[128];} rec;
void entry(void){
    rec.bits=8*sizeof(H);
    rec.pid=GetCurrentProcessId();
    if(!GetCurrentDirectoryW(128,rec.cwd))ExitProcess(204);
    s.size=sizeof(s);
    rec.created=CreateProcessW(0,cmd,0,0,0,0,0,cwd,&s,&p);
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
    p.process=(H)1234;
    p.thread=(H)5678;
    p.pid=p.tid=42;
    rec.missing=CreateProcessW(0,missing,0,0,0,0,0,cwd,&s,&p);
    rec.reason=GetLastError();
    rec.stale=(!!p.process)+2*(!!p.thread)+4*(!!p.pid)+8*(!!p.tid);
    save(report,&rec,sizeof(rec));
    char buf[64]="Child pid=00000000 exit=00000000 missing error=00000000\r\n";
    for(U i=0;i<8;i++){
        buf[10+i]="0123456789abcdef"[(rec.cpid>>(28-i*4))&15];
        buf[24+i]="0123456789abcdef"[(rec.code>>(28-i*4))&15];
        buf[47+i]="0123456789abcdef"[(rec.reason>>(28-i*4))&15];
    }
    U n=0;
    if(!WriteFile(GetStdHandle(-11),buf,57,&n,0)||n!=57)ExitProcess(205);
    ExitProcess(rec.created&&rec.handles==3&&rec.got&&!rec.wait&&rec.closed==3&&
                !rec.missing&&rec.reason==2&&!rec.stale ? 0 : 206);
}
#else
API const W* GetCommandLineW(void);
API int ReadFile(H,void*,U,U*,void*);
static struct {U bits,pid; unsigned char input[16]; W cwd[128],cmd[256];} rec;
void entry(void){
    rec.bits=8*sizeof(H);
    rec.pid=GetCurrentProcessId();
    if(!GetCurrentDirectoryW(128,rec.cwd))ExitProcess(211);
    const W*src=GetCommandLineW();
    if(!src)ExitProcess(212);
    for(U i=0;i<255&&src[i];i++)rec.cmd[i]=src[i];
    H f=CreateFileW(L"seed.dat",0x80000000u,1,0,3,128,0);
    if(f==(H)-1)ExitProcess(213);
    U n=0;
    if(!ReadFile(f,rec.input,sizeof(rec.input),&n,0)||n!=sizeof(rec.input))ExitProcess(214);
    if(!CloseHandle(f))ExitProcess(215);
    save(L"child.bin",&rec,sizeof(rec));
    ExitProcess(rec.input[0]);
}
#endif
