typedef unsigned long long Handle;
typedef unsigned short Wide;
typedef struct {unsigned size,pad;Handle reserved,desktop,title;unsigned x,y,width,height,columns,rows,fill,flags;unsigned short show,reserved_bytes;unsigned pad2;Handle reserved_data,input,output,error;} Start;
typedef struct {Handle process,thread;unsigned pid,tid;} Process;
__declspec(dllimport) int CreateProcessW(const Wide*,Wide*,void*,void*,int,unsigned,void*,const Wide*,Start*,Process*);
__declspec(dllimport) unsigned WaitForSingleObject(Handle,unsigned);
__declspec(dllimport) int GetExitCodeProcess(Handle,unsigned*);
__declspec(dllimport) void ExitProcess(unsigned);
__declspec(dllimport) Handle GetStdHandle(int);
__declspec(dllimport) int WriteFile(Handle,const void*,unsigned,unsigned*,void*);
__declspec(dllimport) int CloseHandle(Handle);
__declspec(dllimport) unsigned GetCurrentProcessId(void);
__declspec(dllimport) unsigned GetLastError(void);
__declspec(dllimport) unsigned GetModuleFileNameW(Handle,Wide*,unsigned);
static volatile unsigned count;
static unsigned seed=SEED;
static void record(char phase,unsigned a,unsigned b,unsigned c,unsigned d) {
    char line[48];
    unsigned v[]={GetCurrentProcessId(),a,b,c,d};
    line[0]=phase;
    for(unsigned i=0;i<5;i++){
        line[1+i*9]=' ';
        for(unsigned j=0;j<8;j++)line[2+i*9+j]="0123456789abcdef"[(v[i]>>(28-4*j))&15];
    }
    line[46]='\n';
    unsigned n=0;
    if(!WriteFile(GetStdHandle(-11),line,47,&n,0)||n!=47)ExitProcess(90);
}
static void run(const Wide*exe,unsigned arg){
    Wide cmd[100];
    unsigned i=0;
    while(exe[i]){cmd[i]=exe[i];++i;}
    cmd[i++]=' ';
    for(unsigned j=0;j<8;j++)cmd[i++]=(Wide)"0123456789abcdef"[(arg>>(28-4*j))&15];
    cmd[i]=0;
    Start startup={0};
    startup.size=sizeof(startup);
    Process p={0};
    record('B',count,arg,0,0);
    Wide path[500];
    unsigned n=GetModuleFileNameW(0,path,500);
    if(!n||n>470)ExitProcess(96);
    while(n && path[n-1]!=92 && path[n-1]!='/')--n;
    if(!n)ExitProcess(97);
    for(unsigned j=0;;j++){path[n+j]=exe[j];if(!exe[j])break;}
    if(!CreateProcessW(path,cmd,0,0,0,0,0,0,&startup,&p)){record('F',GetLastError(),0,0,0);ExitProcess(91);}
    record('C',count,p.pid,p.tid,arg);
    for(unsigned j=0;j<1031;++j)++count;
    if(WaitForSingleObject(p.process,30000)!=0)ExitProcess(92);
    unsigned result=0;
    if(!GetExitCodeProcess(p.process,&result))ExitProcess(93);
    for(unsigned j=0;j<2039;++j)++count;
    record('E',count,p.pid,p.tid,result);
    if(!CloseHandle(p.thread)||!CloseHandle(p.process))ExitProcess(94);
}
static const Wide *volatile names[]={L"alpha.exe",L"stack.exe",L"beta.exe"};
void entry(void){
    count=seed&65535;
    run(names[0],seed);
    run(names[1],seed+1);
    run(names[2],seed+2);
    record('Z',count,0,0,0);
    ExitProcess(0);
}
