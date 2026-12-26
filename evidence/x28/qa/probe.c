/* X28 probes use only ordinary Win32 imports. No expected bytes in either executable. */
typedef unsigned U;
typedef unsigned short W;
typedef unsigned char B;
typedef void *H;
#define API __declspec(dllimport) __stdcall
API void ExitProcess(U);
API U GetCurrentProcessId(void);
API H CreateFileW(const W*,U,U,void*,U,U,H);
API int WriteFile(H,const void*,U,U*,void*);
API int ReadFile(H,void*,U,U*,void*);
API int CloseHandle(H);
API U GetLastError(void);
API H GetStdHandle(int);
API int GetHandleInformation(H,U*);
API U GetTickCount(void);
static B body[8327];
static U readall(H h,B *data,U length){
    U n=0,calls=0;
    while(length){
        if(!ReadFile(h,data,length,&n,0)||!n||n>length)ExitProcess(201);
        ++calls;data+=n;length-=n;
    }
    return calls;
}
static U writeall(H h,const B *data,U length){
    U n=0,calls=0;
    while(length){
        if(!WriteFile(h,data,length,&n,0)||!n||n>length)ExitProcess(202);
        ++calls;data+=n;length-=n;
    }
    return calls;
}
static void save(const W *path,const void *data,U length){
    H f=CreateFileW(path,0x40000000u,0,0,1,128,0);
    if(f==(H)-1) ExitProcess(203);
    writeall(f,data,length);
    if(!CloseHandle(f)) ExitProcess(204);
}
static U low(H h){return (U)(__UINTPTR_TYPE__)h;}
#ifdef PARENT
typedef struct {U size; H reserved,desktop,title; U x,y,w,h,cols,rows,fill,flags;
    W show,bytes; H data,input,output,error;} Start;
typedef struct {H process,thread; U pid,tid;} Process;
typedef struct {U size; H sd; int inherit;} Security;
API int CreateProcessW(const W*,W*,void*,void*,int,U,void*,const W*,Start*,Process*);
API U WaitForSingleObject(H,U);
API int GetExitCodeProcess(H,U*);
API int CreatePipe(H*,H*,Security*,U);
API int SetHandleInformation(H,U,U);
static Start s;
static Process p;
static Security sec={sizeof(sec),0,1};
static H pipes[6];
#ifdef _WIN64
static W cmd[]=L"\"child 32.exe\" 00000000";
#define SEED L"seed64.dat"
#define REPLY L"reply64.bin"
#define REPORT L"parent64.bin"
#else
static W cmd[]=L"\"child 64.exe\" 00000000";
#define SEED L"seed32.dat"
#define REPLY L"reply32.bin"
#define REPORT L"parent32.bin"
#endif
static struct {
    U bits,pid,tok[6],flag[6],child,tx,rx,broken,reason,got,elapsed,wait,code,sentinel;
} r;
void entry(void){
    r.bits=8*sizeof(H);r.pid=GetCurrentProcessId();
    H seed=CreateFileW(SEED,0x80000000u,0,0,3,128,0);
    if(seed==(H)-1)ExitProcess(205);
    readall(seed,body,sizeof(body));
    if(!CloseHandle(seed))ExitProcess(206);
    for(U i=0;i<6;i+=2)
        if(!CreatePipe(pipes+i,pipes+i+1,&sec,0))ExitProcess(207);
    for(U i=0;i<6;++i){
        if(i!=0&&i!=3&&!SetHandleInformation(pipes[i],1,0))ExitProcess(208);
        if(!GetHandleInformation(pipes[i],r.flag+i))ExitProcess(209);
        r.tok[i]=low(pipes[i]);
    }
    B sentinel=0xd5;
    writeall(pipes[5],&sentinel,1);
    if(!CloseHandle(pipes[5]))ExitProcess(210);
    for(U i=0;i<8;i++)cmd[sizeof(cmd)/2-2-i]=L"0123456789abcdef"[(r.tok[4]>>(4*i))&15];
    s.size=sizeof(s);s.flags=0x100;s.input=pipes[0];s.output=s.error=pipes[3];
    if(!CreateProcessW(0,cmd,0,0,1,0,0,0,&s,&p))ExitProcess(211);
    r.child=p.pid;
    if(!CloseHandle(pipes[0])||!CloseHandle(pipes[3]))ExitProcess(212);
    r.tx=writeall(pipes[1],body,sizeof(body));
    if(!CloseHandle(pipes[1]))ExitProcess(213);
    for(U i=0;i<sizeof(body);++i)body[i]=0;
    r.rx=readall(pipes[2],body,sizeof(body));
    U at=GetTickCount();r.got=0xbeef;
    r.broken=ReadFile(pipes[2],&sentinel,1,&r.got,0);
    r.reason=GetLastError();r.elapsed=GetTickCount()-at;
    r.wait=WaitForSingleObject(p.process,5000);
    if(!GetExitCodeProcess(p.process,&r.code))ExitProcess(214);
    sentinel=0;
    readall(pipes[4],&sentinel,1);r.sentinel=sentinel;
    if(!CloseHandle(pipes[2])||!CloseHandle(pipes[4])||!CloseHandle(p.process)||!CloseHandle(p.thread))ExitProcess(215);
    save(REPLY,body,sizeof(body));
    save(REPORT,&r,sizeof(r));
    char msg[]="Pipe reply 8327 bytes. EOF error=00000000 wait_ms=00000000\r\n";
    for(U i=0;i<8;i++){
        msg[33+i]="0123456789abcdef"[(r.reason>>(28-i*4))&15];
        msg[50+i]="0123456789abcdef"[(r.elapsed>>(28-i*4))&15];
    }
    writeall(GetStdHandle(-11),(const B*)msg,sizeof(msg)-1);
    ExitProcess(r.wait||r.broken||r.reason!=109||r.got||r.code!=61||r.sentinel!=0xd5?216:0);
}
#else
API const W* GetCommandLineW(void);
typedef struct {U ok,error,n,value;} Denial;
static struct {U bits,pid,input,output,error,private,readFlags,writeFlags,rx,tx; Denial denied,stale;} c;
static void check(H h,Denial *d){
    B b=0x6c;
    d->n=0xbeef;d->ok=ReadFile(h,&b,1,&d->n,0);
    d->error=GetLastError();d->value=b;
}
void entry(void){
    c.bits=8*sizeof(H);c.pid=GetCurrentProcessId();
    H in=GetStdHandle(-10),out=GetStdHandle(-11);
    c.input=low(in);c.output=low(out);c.error=low(GetStdHandle(-12));
    if(!GetHandleInformation(in,&c.readFlags)||!GetHandleInformation(out,&c.writeFlags))ExitProcess(217);
    const W* arg=GetCommandLineW();
    if(!arg)ExitProcess(218);
    while(*arg)++arg;
    for(int i=-8;i<0;++i)c.private=c.private*16+(arg[i]<='9'?arg[i]-'0':arg[i]-'a'+10);
    __UINTPTR_TYPE__ priv=c.private;
#ifdef _WIN64
    priv|=((__UINTPTR_TYPE__)in)&~(__UINTPTR_TYPE__)0xffffffff;
#endif
    check((H)priv,&c.denied);
    c.rx=readall(in,body,sizeof(body));
    if(!CloseHandle(in))ExitProcess(219);
    check(in,&c.stale);
#ifdef _WIN64
    save(L"arrival64.bin",body,sizeof(body));
#else
    save(L"arrival32.bin",body,sizeof(body));
#endif
    c.tx=writeall(out,body,sizeof(body));
#ifdef _WIN64
    save(L"child64.bin",&c,sizeof(c));
#else
    save(L"child32.bin",&c,sizeof(c));
#endif
    U start=GetTickCount();
    while(GetTickCount()-start<250){}
    /* Exit with stdout open to force OS cleanup and wake a reader. */
    ExitProcess(61);
}
#endif
