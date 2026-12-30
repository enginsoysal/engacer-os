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

typedef U (__stdcall *Getter)(void);
typedef U (__stdcall *Setter)(U);
typedef struct {H process,thread;U pid,tid;} PI;
typedef U (__stdcall *Spawn)(const W*,W*,void*,void*,U,U,void*,const W*,void*,PI*);
API U WaitForSingleObject(H,U);
API U GetExitCodeProcess(H,U*);
API U GetModuleFileNameW(H,W*,U);


typedef H (__stdcall *Man)(const W*,const W*,U);
typedef H (__stdcall *Svc)(H,const W*,U);
typedef U (__stdcall *Query)(H,U*);
typedef U (__stdcall *Make)(H,const W*,U,const W*,U,U,void*,H*,U*);
typedef U (__stdcall *Set)(H,const W*,U,U,const B*,U);
typedef U (__stdcall *Delete)(H,const W*);
typedef U (__stdcall *Start)(H,U,void*);
typedef U (__stdcall *Ctrl)(H,U,U*);
static U out[128];static U *volatile anchor=out;static B seed[128];
static const W name[]=L"EngacerDependencyPeer",key[]=L"System\\CurrentControlSet\\Services\\EngacerDependencyPeer";
#if !CHILD
static U startup[26]; static W app[400],cmd[512];
#endif
void entry(void){
 U n=0;
 H f=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);
 if(!ReadFile(f,seed,128,&n,0)||n!=128||!CloseHandle(f))ExitProcess(81);
 H adv=LoadLibraryA("ADVAPI32.dll");
 Man manager=(Man)GetProcAddress(adv,"OpenSCManagerW");
 Svc service=(Svc)GetProcAddress(adv,"OpenServiceW");
 Query query=(Query)GetProcAddress(adv,"QueryServiceStatus");
 Window close=(Window)GetProcAddress(adv,"CloseServiceHandle");
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();
 InitCommonControls();
 if(!manager||!service||!query||!close)ExitProcess(82);
 H m=manager(0,0,1);out[5]=!!m;
#if CHILD
 (void)key;
 H h=service(m,name,4);
 U v[7]={0};if(!h||!query(h,v))ExitProcess(86);
 if(v[0]!=16||v[1]!=4||v[2]!=1||v[3]||v[4]||v[5]||v[6])ExitProcess(87);
 if(!close(h)||!close(m))ExitProcess(88);
 ExitProcess(1024+seed[2]);
#else
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);U fresh=old!=(H)-1;if(fresh)CloseHandle(old);
 out[2]=fresh;
 out[3]=GetProcAddress(adv,"MissingServiceQA")==0;out[4]=GetLastError();
 Make make=(Make)GetProcAddress(adv,"RegCreateKeyExW");
 Set set=(Set)GetProcAddress(adv,"RegSetValueExW");
 Window regclose=(Window)GetProcAddress(adv,"RegCloseKey");
 Delete del=(Delete)GetProcAddress(adv,"RegDeleteValueW");
 if(!m||!make||!set||!regclose||!del)ExitProcess(84);
 SetLastError(0);out[6]=!!service(m,name,4);out[7]=GetLastError();
 H k=0;out[8]=make((H)0x80000001u,key,0,0,0,0x2001f,0,&k,out+9);
 if(out[8]||!k)goto report;
 U at=GetModuleFileNameW(0,app,400);if(at>=360)goto report;
 while(at&&app[at-1]!='\\')at--;
 if(!at)goto report;
 U dir=at;const W *worker=L"worker.exe";while(*worker)app[at++]=*worker++;app[at]=0;
 out[10]=set(k,L"ImagePath",0,1,(const B*)app,(at+1)*2);
 SetLastError(0);out[11]=!!service(m,L"EngacerDependencyPeerMissing",4);out[12]=GetLastError();
 H h=service(m,name,52);out[13]=!!h;out[14]=h?0:GetLastError();
 if(!h)goto report;
 for(U i=15;i<46;i++)out[i]=0x12348765;
 out[15]=query(h,out+17);out[25]=!!query(h,0);out[26]=GetLastError();
 H low=service(m,name,1);out[27]=!!low;
 SetLastError(0);out[28]=!!query(low,out+30);out[29]=GetLastError();
 out[37]=close(low);SetLastError(0);out[38]=!!query(low,out+39);out[46]=GetLastError();
 SetLastError(0);out[47]=close(low);out[48]=GetLastError();
 SetLastError(0);out[49]=!!query(h,(U*)4);out[50]=GetLastError();
#ifdef _WIN64
 Start start=(Start)GetProcAddress(adv,"StartServiceW");Ctrl control=(Ctrl)GetProcAddress(adv,"ControlService");
 if(!start||!control)goto report;
 out[51]=!!start(h,0,0);out[52]=out[51]?0:GetLastError();if(!out[51])goto report;
 for(U i=0;i<500;i++){if(query(h,out+53)&&out[54]==4)break;Sleep(20);}
 H k32=LoadLibraryA("KERNEL32.dll");
 Spawn spawn=(Spawn)GetProcAddress(k32,"CreateProcessW");
 const W *filename=L"child.exe";at=dir;while(*filename)app[at++]=*filename++;app[at]=0;
 startup[0]=104;
 cmd[0]='"';for(U j=0;j<at;j++)cmd[j+1]=app[j];cmd[at+1]='"';cmd[at+2]=0;
 PI child;
 out[60]=spawn?spawn(app,cmd,0,0,0,0,0,0,startup,&child):0;
 if(out[60]){
 out[61]=WaitForSingleObject(child.process,60000);
 out[62]=GetExitCodeProcess(child.process,out+63);
 out[64]=CloseHandle(child.process);out[65]=CloseHandle(child.thread);
 }
 U v[7];out[66]=control(h,1,v);
 for(U i=0;i<500;i++){if(query(h,out+67)&&out[68]==1)break;Sleep(20);}
#else
 (void)cmd;(void)startup;(void)dir;
#endif
 static const U immutable[7]={1,2,3,4,5,6,7};
 SetLastError(0);out[82]=!!query(h,(U*)immutable);out[83]=GetLastError();
 for(U i=0;i<7;i++)out[84+i]=((const volatile U*)immutable)[i];
 out[74]=close(h);out[75]=del(k,L"ImagePath");out[76]=regclose(k);
 SetLastError(0);out[77]=!!service(m,name,4);out[78]=GetLastError();
 out[79]=close(m);SetLastError(0);out[80]=!!service(m,name,4);out[81]=GetLastError();

report:
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
#endif
}
