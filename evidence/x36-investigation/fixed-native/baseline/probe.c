/* Independent PE32 functional check. Only ordinary data, no code executed on tested pages. */
typedef unsigned U;
typedef unsigned char B;
typedef unsigned short W;
#define API __declspec(dllimport) __stdcall
API void ExitProcess(U);
API U GetCurrentProcessId(void);
API U GetStdHandle(int);
API U WriteFile(U,const void*,U,U*,void*);
API U ReadFile(U,void*,U,U*,void*);
API U CreateFileW(const W*,U,U,void*,U,U,U);
API U CloseHandle(U);
API B* VirtualAlloc(void*,U,U,U);
API U VirtualFree(void*,U,U);
API U VirtualProtect(void*,U,U,U*);
API U GetLastError(void);
API void SetLastError(U);
API U GetTickCount(void);
#pragma section(".priv",read,write)
__declspec(allocate(".priv")) __declspec(align(4096)) static B image[8192]={0x79,0xe7,0x21,0x32};
static U result[64][6],count,file;
#define DOC L"C:\\Users\\Owner\\Documents\\"
#define MARK 0x7be6d91fu
static void save(U op,B *p,U x,U y,U z,U aux){
    if(count==64)ExitProcess(230);
    U *row=result[count++];
    row[0]=op;row[1]=(U)p;row[2]=x;row[3]=y;row[4]=z;row[5]=aux;
}
static void observe(U stage,B *p){
    U r[]={stage,(U)p},n;
    char line[20];
    line[0]='P';
    for(U i=0;i<2;++i){
        line[1+i*9]=' ';
        for(U j=0;j<8;++j)line[2+i*9+j]="0123456789abcdef"[(r[i]>>(28-4*j))&15];
    }
    line[19]='\n';
    if(!WriteFile(GetStdHandle(-11),line,sizeof(line),&n,0)||n!=sizeof(line))ExitProcess(211);
    U start=GetTickCount();
    do{for(volatile U spin=0;spin<200000;++spin){}}
    while((U)(GetTickCount()-start)<1700);
}
static void change(B *p,U n,U flags,U nullOutput){
    U old=MARK;
    SetLastError(0);
    U r=VirtualProtect(p,n,flags,nullOutput?0:&old);
    U err=GetLastError();
    save(nullOutput?2:1,p,n,flags,r?0:err,old);
    if(!r&&!err)ExitProcess(210);
}
static void readWord(B *p){
    U n=MARK,before=*(volatile U*)p;
    SetLastError(0);
    U r=ReadFile(file,p,4,&n,0);
    U e=GetLastError();
    save(3,p,before,n,r?0:e,*(volatile U*)p);
    if(!r&&!e)ExitProcess(214);
}
static void release(B *p){
    SetLastError(0);
    U r=VirtualFree(p,0,0x8000);
    save(4,p,r,0,r?0:GetLastError(),0);
}
void entry(void){
    B *a=VirtualAlloc(0,65536,0x3000,4);
    B *b=VirtualAlloc(0,8192,0x3000,4);
    if(!a||!b)ExitProcess(201);
    save(0,a,(U)b,(U)image,GetCurrentProcessId(),sizeof(void*));
    file=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,128,0);
    if(file==(U)-1)ExitProcess(202);
    readWord(a);
    change(a+13,11,2,0);
    observe(1,a);
    readWord(a);readWord(a+4096);
    change(a,4096,4,0);readWord(a);
    change(a,4096,32,0);
    observe(2,a);
    readWord(a);readWord(a+4096);
    change(a,1,4,0);readWord(a);
    change(a,4096,64,0);
    change(a,4096,2,1);
    change(a,0,2,0);
    change((B*)0xfffff000u,8192,2,0);
    change(0,4096,2,0);
    change(a+65535,2,2,0);
    readWord(a+61440);readWord(b);readWord(a);
    change(image,4096,2,0);
    observe(3,image);
    readWord(image);readWord(image+4096);
    change(image,4096,4,0);readWord(image);
    change(image,4096,32,0);
    change(image,4096,64,0);readWord(image);
    change(b+4095,2,2,0);
    readWord(b);readWord(b+4096);
    change(b,8192,4,0);
    readWord(b);readWord(b+4096);
    observe(4,a);
    release(a);
    change(a,1,2,0);
    readWord(b);
    release(b);
    CloseHandle(file);
    U dest=CreateFileW(DOC L"report.bin",0x40000000,0,0,2,128,0);
    if(dest==(U)-1)ExitProcess(203);
    U n=0;
    if(!WriteFile(dest,result,count*sizeof(result[0]),&n,0)||n!=count*sizeof(result[0]))ExitProcess(204);
    if(!CloseHandle(dest))ExitProcess(205);
    ExitProcess(0);
}
