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


void entry(void){
 HANDLE manager=OpenSCManagerW(0,0,3);
 require(manager!=0,201);
 HANDLE service=OpenServiceW(manager,name,52);
 require(service!=0,202);
 Status s;
 require(QueryServiceStatus(service,&s)&&s.state==1,203);
 require(StartServiceW(service,0,0),204);
 require(QueryServiceStatus(service,&s),205);
 require(s.state==2&&s.accepted==0,206);
 require(!ControlService(service,1,&s)&&GetLastError()==1061,207);
 for(unsigned i=0;i<500;i++){
  require(QueryServiceStatus(service,&s),208);
  if(s.state==4){
   require(s.accepted==1,209);
   require(CloseServiceHandle(service)&&CloseServiceHandle(manager),210);
   ExitProcess(0);
  }
  Sleep(10);
 }
 ExitProcess(211);
}
