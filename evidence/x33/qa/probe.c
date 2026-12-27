/* X33. Service setup based on tests/m14/dependency261216_service.c. */
typedef unsigned U;
typedef unsigned char B;
typedef unsigned short W;
typedef void *H;
#ifdef LIBRARY
static volatile U attach;
static volatile U *volatile address=&attach;
int __stdcall DllMain(H module,U why,H reserved){
    if(why==1)++attach;
    return 1;
}
__declspec(dllexport) U Measure(U input){
    return (input*2654435761u+*address)^SALT;
}
#else
/* Minimal background service and controller for the two-app dependency test. */
typedef unsigned short WCHAR;
typedef unsigned long long HANDLE;
typedef struct { unsigned type,state,accepted,win32,service,checkpoint,hint; } Status;
typedef struct { const WCHAR *name; void (*entry)(unsigned,WCHAR **); } Service;

__declspec(dllimport) void ExitProcess(unsigned);
__declspec(dllimport) unsigned GetLastError(void);
__declspec(dllimport) unsigned GetModuleFileNameW(HANDLE,WCHAR*,unsigned);
__declspec(dllimport) void Sleep(unsigned);
__declspec(dllimport) HANDLE CreateEventW(void*,int,int,const WCHAR*);
__declspec(dllimport) int SetEvent(HANDLE);
__declspec(dllimport) int CloseHandle(HANDLE);
__declspec(dllimport) unsigned WaitForSingleObject(HANDLE,unsigned);
__declspec(dllimport) HANDLE OpenSCManagerW(const WCHAR*,const WCHAR*,unsigned);
__declspec(dllimport) HANDLE OpenServiceW(HANDLE,const WCHAR*,unsigned);
__declspec(dllimport) HANDLE CreateServiceW(HANDLE,const WCHAR*,const WCHAR*,unsigned,unsigned,unsigned,
                                          unsigned,const WCHAR*,const WCHAR*,unsigned*,const WCHAR*,const WCHAR*,const WCHAR*);
__declspec(dllimport) int CloseServiceHandle(HANDLE);
__declspec(dllimport) int StartServiceW(HANDLE,unsigned,const WCHAR *const *);
__declspec(dllimport) int ControlService(HANDLE,unsigned,Status *);
__declspec(dllimport) int QueryServiceStatus(HANDLE,Status *);
__declspec(dllimport) int StartServiceCtrlDispatcherW(const Service *);
__declspec(dllimport) HANDLE RegisterServiceCtrlHandlerW(const WCHAR *,void (*)(unsigned));
__declspec(dllimport) int SetServiceStatus(HANDLE,const Status *);

static const WCHAR name[]=L"ParallelCounter";
static void require(int success,unsigned error){if(!success)ExitProcess(error);}

__declspec(dllimport) unsigned GetCurrentProcessId(void);
__declspec(dllimport) HANDLE CreateFileW(const WCHAR*,unsigned,unsigned,void*,unsigned,unsigned,HANDLE);
__declspec(dllimport) int WriteFile(HANDLE,const void*,unsigned,unsigned*,void*);
__declspec(dllimport) int ReadFile(HANDLE,void*,unsigned,unsigned*,void*);
__declspec(dllimport) HANDLE LoadLibraryW(const WCHAR*);
__declspec(dllimport) HANDLE GetProcAddress(HANDLE,const char*);
__declspec(dllimport) int FreeLibrary(HANDLE);
typedef unsigned U;
#define DOCS L"C:\\Users\\Owner\\Documents\\"
typedef struct {U phase,pid,seed,error,value,version;} Request;
typedef struct {Request req;U service,serial,answer;} Response;
static WCHAR request[]=DOCS L"request0.bin";
static WCHAR response[]=DOCS L"reply0.bin";
static WCHAR result[]=DOCS L"result0.bin";
#define SET(s,i) (s[sizeof(s)/sizeof(*s)-6]=(WCHAR)('0'+i))
static U read(const WCHAR*path,void*data,U size){
    HANDLE f=CreateFileW(path,0x80000000u,1,0,3,128,0);
    if(f==~0ull)return 0;
    U n=0;
    if(!ReadFile(f,data,size,&n,0))n=0;
    if(!CloseHandle(f))ExitProcess(201);
    return n==size;
}
static void save(const WCHAR*path,const void*data,U size){
    HANDLE f=CreateFileW(path,0x40000000u,0,0,1,128,0);
    U n=0;
    if(f==~0ull) ExitProcess(202);
    if(!WriteFile(f,data,size,&n,0)||n!=size)ExitProcess(203);
    if(!CloseHandle(f))ExitProcess(204);
}
#ifdef APP
static Request req;
static Response received;
void entry(void){
    U input[8];
    if(!read(DOCS L"seed.bin",input,sizeof(input)))ExitProcess(205);
    U i=0;
    for(;i<8;i++){
        SET(response,i);
        if(!read(response,&received,sizeof(received)))break;
    }
    if(i==8)ExitProcess(206);
    SET(request,i);SET(result,i);
    req.seed=input[i];req.pid=GetCurrentProcessId();req.phase=i;req.version=VERSION;
    if(!i)save(DOCS L"mydata.bin",input,sizeof(input));
    HANDLE dll=LoadLibraryW(L"sample.dll");
    if(!dll)req.error=GetLastError();
    else{
        U (*measure)(U)=(void*)GetProcAddress(dll,"Measure");
        if(!measure)ExitProcess(207);
        req.value=measure(req.seed);
        if(!FreeLibrary(dll))ExitProcess(208);
    }
    save(request,&req,sizeof(req));
    for(U attempt=0;attempt<500;attempt++){
        if(read(response,&received,sizeof(received))){
            save(result,&received,sizeof(received));
            ExitProcess(req.error);
        }
        Sleep(100);
    }
    ExitProcess(209);
}
#elif defined(SERVICE_WORKER)
static Response reply;
static HANDLE stop;
static void handle(unsigned command){if(command==1)SetEvent(stop);}
static void main_service(unsigned argc,WCHAR **argv){
    require(argc==1,220);
    stop=CreateEventW(0,1,0,0);
    require(stop!=0,221);
    HANDLE handler=RegisterServiceCtrlHandlerW(argv[0],handle);
    Status state={.type=16,.state=4,.accepted=1};
    require(handler&&SetServiceStatus(handler,&state),222);
    reply.service=GetCurrentProcessId();
    U i=0;
    while(i<8){
        SET(response,i);
        Response old;
        if(!read(response,&old,sizeof(old)))break;
        ++i;
    }
    for(;;){
        U rc=WaitForSingleObject(stop,250);
        if(!rc)break;
        require(rc==258,223);
        if(i>=8)continue;
        SET(request,i);SET(response,i);
        if(!read(request,&reply.req,sizeof(reply.req)))continue;
        reply.serial++;
        reply.answer=(reply.req.seed*314159u+reply.req.value)^reply.req.error^reply.req.pid^reply.service^reply.serial^SALT;
        save(response,&reply,sizeof(reply));
        ++i;
    }
    require(CloseHandle(stop),224);
    state.state=1;
    state.accepted=0;
    require(SetServiceStatus(handler,&state),225);
}
static const Service dispatcher[]={{name,main_service},{0,0}};
void entry(void){require(StartServiceCtrlDispatcherW(dispatcher),226);ExitProcess(0);}

#else
void entry(void){
    HANDLE manager=OpenSCManagerW(0,0,3);
    require(manager!=0,230);
    HANDLE service=OpenServiceW(manager,name,52);
#ifndef SERVICE_STOP
    if(!service&&GetLastError()==1060){
        WCHAR path[260];
        unsigned count=GetModuleFileNameW(0,path,260);
        static const WCHAR worker[]=L"worker.exe";
        require(count&&count<260,231);
        while(count&&path[count-1]!=92)--count;
        require(count&&count+sizeof(worker)/sizeof(*worker)<=260,232);
        for(unsigned i=0;i<sizeof(worker)/sizeof(*worker);++i)path[count+i]=worker[i];
        service=CreateServiceW(manager,name,0,52,16,3,1,path,0,0,0,0,0);
    }
    require(service&&StartServiceW(service,0,0),233);
    const unsigned wanted=4;
#else
    Status before;
    require(service&&QueryServiceStatus(service,&before)&&before.state==4,234);
    require(ControlService(service,1,&before),235);
    const unsigned wanted=1;
#endif
    for(unsigned attempt=0;attempt<500;++attempt){
        Status observed;
        require(QueryServiceStatus(service,&observed),236);
        if(observed.state==wanted){
            require(CloseServiceHandle(service)&&CloseServiceHandle(manager),237);
            ExitProcess(0);
        }
        Sleep(10);
    }
    ExitProcess(238);
}
#endif

#endif
