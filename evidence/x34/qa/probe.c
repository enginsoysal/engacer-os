/* X34 installed program, computes a response from the user challenge and all files. */
typedef unsigned U;
typedef unsigned char B;
typedef unsigned short W;
typedef void *H;
#define API __declspec(dllimport) __stdcall
#define DOCS L"C:\\Users\\Owner\\Documents\\"
API void ExitProcess(U);
API U GetCurrentProcessId(void);
API U GetModuleFileNameW(H,W*,U);
API H CreateFileW(const W*,U,U,void*,U,U,H);
API int WriteFile(H,const void*,U,U*,void*);
API int ReadFile(H,void*,U,U*,void*);
API int CloseHandle(H);
static B data[16384];
static W path[260];
static struct {U pid,bits,seed,count,result;} report;
static void read(const W*name,void*b,U length){
    H f=CreateFileW(name,0x80000000u,1,0,3,128,0);
    if(f==(H)-1)ExitProcess(201);
    U n=0;if(!ReadFile(f,b,length,&n,0)||n!=length)ExitProcess(202);
    if(!CloseHandle(f))ExitProcess(203);
}
void entry(void){
    report.pid=GetCurrentProcessId();
    report.bits=sizeof(H)*8;
    read(DOCS L"seed.bin",&report.seed,4);
    U at=GetModuleFileNameW(0,path,260);
    if(!at||at>240)ExitProcess(204);
    while(at&&path[at-1]!='\\')--at;
    if(!at)ExitProcess(205);
    U result=report.seed;
    for(U i=0;i<20;i++){
        const W *file=L"part00.bin";
        for(U j=0;j<11;j++)path[at+j]=file[j];
        path[at+4]=(W)('0'+i/10);
        path[at+5]=(W)('0'+i%10);
        read(path,data,sizeof(data));
        ++report.count;
        for(U j=0;j<sizeof(data);j++)result=(result^data[j])*16777619u;
    }
    report.result=result;
    H f=CreateFileW(DOCS L"result.bin",0x40000000u,0,0,1,128,0);
    if(f==(H)-1)ExitProcess(206);
    U n=0;if(!WriteFile(f,&report,sizeof(report),&n,0)||n!=sizeof(report))ExitProcess(207);
    if(!CloseHandle(f))ExitProcess(208);
    ExitProcess(0);
}
