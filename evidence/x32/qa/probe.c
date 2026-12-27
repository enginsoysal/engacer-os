/* X32 independent guest probes. Only the DLL receives its random constant. */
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
#define API __declspec(dllimport) __stdcall
API void ExitProcess(U);
API U GetCurrentProcessId(void);
API H CreateFileW(const W*,U,U,void*,U,U,H);
API int WriteFile(H,const void*,U,U*,void*);
API int ReadFile(H,void*,U,U*,void*);
API int CloseHandle(H);
API U GetLastError(void);
API H GetStdHandle(int);
API H LoadLibraryW(const W*);
API H GetProcAddress(H,const char*);
API int FreeLibrary(H);
typedef U (*Measure)(U);
API U GetTempPathW(U,W*);
API H CreateEventW(void*,int,int,const W*);
API U WaitForSingleObject(H,U);
API int RegOpenKeyExW(H,const W*,U,U,H*);
API int RegQueryValueExW(H,const W*,U*,U*,B*,U*);
API int RegCreateKeyExW(H,const W*,U,W*,U,U,void*,H*,U*);
API int RegSetValueExW(H,const W*,U,U,const B*,U);
API int RegCloseKey(H);
#define USER ((H)(__INTPTR_TYPE__)(int)0x80000001u)
#define KEY L"Software\\Field"
#ifdef METER
#define OWN L"meter"
#define FOREIGN L"remote"
#define ID L"a"
#define OTHER L"b"
#else
#define OWN L"remote"
#define FOREIGN L"meter"
#define ID L"b"
#define OTHER L"a"
#endif
#ifdef _WIN64
#define WIDTH L"64"
#define ALT L"32"
#else
#define WIDTH L"32"
#define ALT L"64"
#endif
#define SYSTEM L"C:\\Windows\\System32\\"
#define DOCS L"C:\\Users\\Owner\\Documents\\"
#define ME ID WIDTH L".bin"
#define THEM OTHER ALT L".bin"
static B file[8192];
static U read(const W *path,void *data,U length){
    H f=CreateFileW(path,0x80000000u,1,0,3,128,0);
    if(f==(H)-1)return 0;
    U n=0;if(!ReadFile(f,data,length,&n,0))n=0;
    if(!CloseHandle(f))ExitProcess(203);
    return n;
}
static void save(const W *path,const void *data,U length,U create){
    H f=CreateFileW(path,0x40000000u,0,0,create,128,0);
    if(f==(H)-1) ExitProcess(204);
    U n=0;if(!WriteFile(f,data,length,&n,0)||n!=length)ExitProcess(205);
    if(!CloseHandle(f))ExitProcess(206);
}
typedef struct {U pid,signal;} Signal;
static struct {
    U bits,pid,input,needed,actual,one,commonResult,uniqueResult,first;
    Signal sent,received;
    U sharedTemp,ownTemp,sharedReg,ownReg,foreignDLL,foreignFile,foreignReg;
    W temp[128];
} r;
static W path[180];
static const W *temporary(const W *leaf){
    U i=0;
    for(;i<r.actual;i++)path[i]=r.temp[i];
    for(;*leaf;leaf++)path[i++]=*leaf;
    path[i]=0;return path;
}
static U query(H key,const W *name){
    U size=4,type=0,value=0;
    if(RegQueryValueExW(key,name,0,&type,(B*)&value,&size)||type!=4||size!=4)ExitProcess(216);
    return value;
}
static H load(const W*name,Measure*out){
    H m=LoadLibraryW(name);
    if(!m)ExitProcess(207);
    *out=(Measure)GetProcAddress(m,"Measure");
    if(!*out)ExitProcess(208);
    return m;
}
void entry(void){
    r.bits=8*sizeof(H);r.pid=GetCurrentProcessId();
    if(read(DOCS L"seed" ME,&r.input,4)!=4)ExitProcess(209);
    W small[2]={0,0xbeef};
    r.needed=GetTempPathW(1,small);r.one=small[1];
    r.actual=GetTempPathW(128,r.temp);
    if(!r.actual||r.actual>=128||r.temp[r.actual-1]!='\\')ExitProcess(210);
    U n=read(SYSTEM L"sample.dll",file,sizeof(file));
    if(!n)ExitProcess(211);
    save(DOCS L"opened" ME,file,n,1);
    Measure common,unique;
    H m=load(SYSTEM L"sample.dll",&common);
    r.first=common(r.input);
    U value=r.first^0x7355a94au;
    save(temporary(L"common.dat"),&value,4,2);
    save(temporary(OWN L".dat"),&r.first,4,2);
    H reg=0;
    U disposition=0;
    if(RegCreateKeyExW(USER,KEY,0,0,0,3,0,&reg,&disposition))ExitProcess(212);
    if(RegSetValueExW(reg,L"Data",0,4,(const B*)&r.input,4)||RegSetValueExW(reg,OWN,0,4,(const B*)&value,4))ExitProcess(213);
    if(RegCloseKey(reg))ExitProcess(214);
    r.sent.pid=r.pid;r.sent.signal=r.input^r.pid^r.first;
    save(DOCS L"ready" ME,&r.sent,sizeof(r.sent),1);
    H timer=CreateEventW(0,1,0,0);
    if(!timer)ExitProcess(215);
    for(U i=0;read(DOCS L"ready" THEM,&r.received,sizeof(r.received))!=sizeof(r.received);i++){
        if(i>700||WaitForSingleObject(timer,200)!=258)ExitProcess(217);
    }
    if(!CloseHandle(timer))ExitProcess(218);
    if(read(temporary(L"common.dat"),&r.sharedTemp,4)!=4||read(temporary(OWN L".dat"),&r.ownTemp,4)!=4)ExitProcess(219);
    H other=CreateFileW(temporary(FOREIGN L".dat"),0x80000000u,1,0,3,128,0);
    if(other==(H)-1)r.foreignFile=GetLastError();else CloseHandle(other);
    if(RegOpenKeyExW(USER,KEY,0,1,&reg))ExitProcess(220);
    r.sharedReg=query(reg,L"Data");r.ownReg=query(reg,OWN);
    U bytes=4,type=0,unused=0;
    r.foreignReg=RegQueryValueExW(reg,FOREIGN,0,&type,(B*)&unused,&bytes);
    if(RegCloseKey(reg))ExitProcess(221);
    r.commonResult=common(r.sharedReg^r.sharedTemp^r.received.signal);
    if(!FreeLibrary(m))ExitProcess(222);
    m=load(SYSTEM OWN L".dll",&unique);
    r.uniqueResult=unique(r.ownReg^r.ownTemp^r.received.pid);
    if(!FreeLibrary(m))ExitProcess(223);
    m=LoadLibraryW(SYSTEM FOREIGN L".dll");
    if(!m)r.foreignDLL=GetLastError();else FreeLibrary(m);
    save(DOCS L"record" ME,&r,sizeof(r),1);
    ExitProcess(0);
}
#endif
