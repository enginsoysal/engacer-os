/* X29 independent guest probes. Only the DLL receives its random constant. */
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
#ifdef METER
#define OWN L"meter.dll"
#define FOREIGN L"remote.dll"
#define ID L"a"
#else
#define OWN L"remote.dll"
#define FOREIGN L"meter.dll"
#define ID L"b"
#endif
#ifdef _WIN64
#define WIDTH L"64"
#else
#define WIDTH L"32"
#endif
#define SYSTEM L"C:\\Windows\\System32\\"
#define DOCS L"C:\\Users\\Owner\\Documents\\"
static B file[8192];
static U read(const W *path,void *data,U length){
    H f=CreateFileW(path,0x80000000u,0,0,3,128,0);
    if(f==(H)-1) ExitProcess(201);
    U n=0;if(!ReadFile(f,data,length,&n,0)||!n)ExitProcess(202);
    if(!CloseHandle(f))ExitProcess(203);
    return n;
}
static void save(const W *path,const void *data,U length,U create){
    H f=CreateFileW(path,0x40000000u,0,0,create,128,0);
    if(f==(H)-1) ExitProcess(204);
    U n=0;if(!WriteFile(f,data,length,&n,0)||n!=length)ExitProcess(205);
    if(!CloseHandle(f))ExitProcess(206);
}
typedef struct {U loaded,error,called,result,released;} Call;
static struct {U bits,pid,input,size;Call absolute,leaf,foreign,bareForeign;U opened,openError;} r;
static void test(const W *name,Call *call){
    H m=LoadLibraryW(name);
    if(!m){call->error=GetLastError();return;}
    call->loaded=1;
    Measure run=(Measure)GetProcAddress(m,"Measure");
    if(run){call->called=1;call->result=run(r.input);}
    else call->error=GetLastError();
    call->released=FreeLibrary(m);
}
void entry(void){
    r.bits=8*sizeof(H);r.pid=GetCurrentProcessId();
    if(read(DOCS L"shared.dat",&r.input,4)!=4)ExitProcess(207);
    r.size=read(SYSTEM OWN,file,sizeof(file));
    save(DOCS L"opened" ID WIDTH L".bin",file,r.size,1);
    test(SYSTEM OWN,&r.absolute);
    test(OWN,&r.leaf);
    test(SYSTEM FOREIGN,&r.foreign);
    test(FOREIGN,&r.bareForeign);
    H other=CreateFileW(SYSTEM FOREIGN,0x80000000u,0,0,3,128,0);
    if(other!=(H)-1){r.opened=1;CloseHandle(other);}
    else r.openError=GetLastError();
    save(DOCS L"record" ID WIDTH L".bin",&r,sizeof(r),1);
    save(DOCS L"shared.dat",&r.absolute.result,4,2);
    char msg[]="Input=00000000 result=00000000 bare=00000000 missing=00000000\r\n";
    for(U i=0;i<8;i++){
        msg[6+i]="0123456789abcdef"[(r.input>>(28-i*4))&15];
        msg[22+i]="0123456789abcdef"[(r.absolute.result>>(28-i*4))&15];
        msg[36+i]="0123456789abcdef"[(r.leaf.result>>(28-i*4))&15];
        msg[53+i]="0123456789abcdef"[(r.foreign.error>>(28-i*4))&15];
    }
    U n;
    if(!WriteFile(GetStdHandle(-11),msg,sizeof(msg)-1,&n,0)||n!=sizeof(msg)-1)ExitProcess(208);
    ExitProcess(r.absolute.called&&r.leaf.called&&!r.foreign.loaded&&!r.bareForeign.loaded&&!r.opened?0:209);
}
#endif
