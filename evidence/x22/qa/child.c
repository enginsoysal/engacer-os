typedef unsigned char Byte;
typedef unsigned short Wide;
typedef unsigned U;
#define API __declspec(dllimport) __stdcall
API void ExitProcess(U);
API U GetCurrentProcessId(void);
API const Wide* GetCommandLineW(void);
API U GetStdHandle(int);
API U WriteFile(U,const void*,U,U*,void*);
API U ReadFile(U,void*,U,U*,void*);
API U CreateFileW(const Wide*,U,U,void*,U,U,U);
API U CloseHandle(U);
API Byte* VirtualAlloc(void*,U,U,U);
API U VirtualFree(void*,U,U);
API U GetLastError(void);
API void SetLastError(U);
#define HERE(dst) __asm__ volatile("movl %%esp,%0":"=r"(dst)::"memory")
#define DOC L"C:\\Users\\Owner\\Documents\\"
#define INVALID 0xffffffffu
static U pid;
__declspec(noinline) static void logcall(U id,U pre,U post,U result,U err,U n){
    U a[]={pid,id,pre,post,result,err,n};
    char text[65];text[0]='I';
    for(U i=0;i<7;i++){
        text[1+i*9]=' ';
        for(U j=0;j<8;j++)text[2+i*9+j]="0123456789abcdef"[(a[i]>>(28-4*j))&15];
    }
    text[64]='\n';
    U written=0;
    if(!WriteFile(GetStdHandle(-11),text,65,&written,0)||written!=65)ExitProcess(201);
    if(pre!=post)ExitProcess(202);
}
#define CALL(id,expr,good) do { \
    U pre,post; SetLastError(0);HERE(pre); expr; HERE(post); \
    U err=GetLastError(); logcall(id,pre,post,(U)r,err,n); \
    if(!(good))ExitProcess(100+id); \
}while(0)
#define OPEN(id,leaf,access,mode) do{ n=0; CALL(id,r=CreateFileW(DOC leaf,access,0,0,mode,0x80,0),r!=INVALID);h=r; }while(0)
#define CLOSE(id) do { n=0; CALL(id,r=CloseHandle(h),r); }while(0)
static U length(void){
    const Wide *p=GetCommandLineW();
    while(*p&&*p!=' ')++p;
    if(!*p)ExitProcess(203);
    U x=0;
    for(U i=0;i<8;i++){
        U c=*++p;
        if(c>='0'&&c<='9')c-='0';
        else if(c>='a'&&c<='f')c=c-'a'+10;
        else ExitProcess(204);
        x=x*16+c;
    }
    if(x<8193||x>65536)ExitProcess(205);
    return x;
}
void entry(void){
    pid=GetCurrentProcessId();
    U len=length(),h,r,n=0;
    Byte *buf;
    CALL(1,r=(U)VirtualAlloc(0,8192,0x3000,4),r);
    buf=(Byte*)r;
    for(U i=0;i<8192;i++)buf[i]=(Byte)(i*19+13);
    OPEN(2,L"guard.bin",0x40000000,3);
    n=INVALID;
    CALL(3,r=WriteFile(h,0,17,&n,0),!r&&err==998&&n==0);
    n=INVALID;
    CALL(4,r=WriteFile(h,buf,8193,&n,0),!r&&err==998&&n==0);
    CLOSE(5);
    OPEN(6,L"input.bin",0x80000000,3);
    n=INVALID;
    CALL(7,r=ReadFile(h,0,17,&n,0),!r&&err==998&&n==0);
    n=INVALID;
    CALL(8,r=ReadFile(h,buf,8193,&n,0),!r&&err==998&&n==0);
    U hash=2166136261u;
    for(U i=0;i<8192;i++){
        if(((volatile Byte*)buf)[i]!=(Byte)(i*19+13))ExitProcess(206);
        hash=(hash^((volatile Byte*)buf)[i])*16777619u;
    }
    n=hash;
    CALL(9,r=VirtualFree(buf,0,0x8000),r);
    n=len;
    CALL(10,r=(U)VirtualAlloc(0,len*2,0x3000,4),r);
    buf=(Byte*)r;
    for(U i=0;i<len*2;i++)if(((volatile Byte*)buf)[i]!=0)ExitProcess(208);
    n=0;
    CALL(11,r=ReadFile(h,buf,len,&n,0),r&&n==len);
    CLOSE(12);
    for(U i=0;i<len;i++)buf[len+i]=buf[len-1-i]^(Byte)(i*139+37);
    OPEN(13,L"output.bin",0x40000000,1);
    CALL(14,r=WriteFile(h,buf+len,len,&n,0),r&&n==len);
    CLOSE(15);
    OPEN(16,L"output.bin",0x80000000,3);
    CALL(17,r=ReadFile(h,buf,len,&n,0),r&&n==len);
    CLOSE(18);
    hash=2166136261u;
    for(U i=0;i<len;i++){
        if(buf[i]!=buf[len+i])ExitProcess(207);
        hash=(hash^buf[i])*16777619u;
    }
    n=hash;
    CALL(19,r=VirtualFree(buf,0,0x8000),r);
    n=0;
    CALL(20,r=VirtualFree(buf,0,0x8000),!r&&err==487);
    ExitProcess(hash);
}

