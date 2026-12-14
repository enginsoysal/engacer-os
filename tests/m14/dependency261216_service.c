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

static const WCHAR name[]=L"EngacerDependencyPeer";
static void require(int success,unsigned error){if(!success)ExitProcess(error);}

#ifdef SERVICE_WORKER
static HANDLE stop;
static void handle(unsigned command){if(command==1)SetEvent(stop);}
static void main_service(unsigned argc,WCHAR **argv){
    require(argc==1,220);
    stop=CreateEventW(0,1,0,0);
    require(stop!=0,221);
    HANDLE handler=RegisterServiceCtrlHandlerW(argv[0],handle);
    Status state={.type=16,.state=4,.accepted=1};
    require(handler&&SetServiceStatus(handler,&state),222);
    require(WaitForSingleObject(stop,120000)==0,223);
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
        static const WCHAR worker[]=L"late-peer.exe";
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
