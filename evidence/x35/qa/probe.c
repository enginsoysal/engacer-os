/* X35 PE64. The same holder runs with and without a generation transition. */
typedef unsigned U;
typedef unsigned char B;
typedef unsigned short W;
typedef void *H;
#define API __declspec(dllimport) __stdcall
API void ExitProcess(U);
API U GetCurrentProcessId(void);
API U GetModuleFileNameW(H,W*,U);
API U GetLastError(void);
API H CreateFileW(const W*,U,U,void*,U,U,H);
API int WriteFile(H,const void*,U,U*,void*);
API int ReadFile(H,void*,U,U*,void*);
API int CloseHandle(H);
API H GetStdHandle(int);
API void Sleep(U);
API int RegOpenKeyExW(H,const W*,U,U,H*);
API int RegQueryValueExW(H,const W*,U*,U*,B*,U*);
API int RegCloseKey(H);
#define MACHINE ((H)(__INTPTR_TYPE__)(int)0x80000002u)
static struct {U pid,bits,firstOk,firstCount,firstWord,firstQuery,firstType,firstBytes,firstValue;
               U secondOk,secondError,secondCount,secondWord,secondQuery,secondType,secondBytes,secondValue;} report;
static char text[256];
static H console;
static void print(char label,U words){
    U n=0;text[0]=label;
    for(U i=0;i<words;i++){
        U word=((U*)&report)[i];
        text[1+i*9]=' ';
        for(U j=0;j<8;j++)text[2+i*9+j]="0123456789abcdef"[(word>>(28-4*j))&15];
    }
    text[1+words*9]='\r';text[2+words*9]='\n';
    if(!WriteFile(console,text,3+words*9,&n,0)||n!=3+words*9)ExitProcess(201);
}
static W path[260];
void entry(void){
    report.pid=GetCurrentProcessId();
    report.bits=sizeof(H)*8;
    console=GetStdHandle(-11);
    U at=GetModuleFileNameW(0,path,260);
    if(!at||at>240)ExitProcess(202);
    while(at&&path[at-1]!='\\')--at;
    if(!at)ExitProcess(203);
    const W*leaf=L"data.bin";
    for(U i=0;i<9;i++)path[at+i]=leaf[i];
    H f=CreateFileW(path,0x80000000u,1,0,3,128,0);
    if(f==(H)-1)ExitProcess(204);
    H reg=0;
    if(RegOpenKeyExW(MACHINE,L"Software\\Field",0,1,&reg))ExitProcess(205);
    report.firstOk=ReadFile(f,&report.firstWord,4,&report.firstCount,0);
    report.firstBytes=4;
    report.firstQuery=RegQueryValueExW(reg,L"Value",0,&report.firstType,(B*)&report.firstValue,&report.firstBytes);
    print('A',9);
#ifdef HOLD
    Sleep(16000);
#endif
    report.secondCount=report.secondWord=report.secondType=report.secondValue=0x5ca789bd;
    report.secondBytes=4;
    report.secondOk=ReadFile(f,&report.secondWord,4,&report.secondCount,0);
    report.secondError=report.secondOk?0:GetLastError();
    report.secondQuery=RegQueryValueExW(reg,L"Value",0,&report.secondType,(B*)&report.secondValue,&report.secondBytes);
    print('B',17);
    CloseHandle(f);
    RegCloseKey(reg);
    ExitProcess(0);
}
