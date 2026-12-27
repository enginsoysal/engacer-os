/* Identical source and input on both architectures. */
typedef unsigned U;
typedef unsigned char B;
typedef unsigned short W;
typedef __UINTPTR_TYPE__ H;
#define API __declspec(dllimport) __stdcall
API void ExitProcess(U);
API U GetCurrentProcessId(void);
API U WriteFile(H,const void*,U,U*,void*);
API U ReadFile(H,void*,U,U*,void*);
API H CreateFileW(const W*,U,U,void*,U,U,H);
API U CloseHandle(H);
API U GetLastError(void);
API void SetLastError(U);
API int MulDiv(int,int,int);
API U GetVersion(void);
API U GetFileSize(H,U*);
API int lstrlenA(const char*);
API int lstrlenW(const W*);
#define DECL(name) API U name##A(char*,U); API U name##W(W*,U);
DECL(GetSystemDirectory)
DECL(GetWindowsDirectory)
DECL(GetSystemWindowsDirectory)
#define DOC L"C:\\Users\\Owner\\Documents\\"
#define MARK 0x4ab251edu
#define COUNT 256
typedef struct {U ret,err,high;} File;
typedef struct {U cap,ret,err;B buf[64];} Directory;
static struct {U pid,bits,version,bytes,tail;File sizes[5];U lengths[12];U math[COUNT];Directory dirs[6][5];} record;
static U * volatile anchor=&record.version;
static B longA[8300];
static W longW[4300];
static int triples[COUNT][3];
static void check(U ok,U err){if(!ok)ExitProcess(err);}
static void measure(H h,unsigned i,int high){
    File *x=&record.sizes[i];
    x->high=MARK;
    SetLastError(MARK);
    x->ret=GetFileSize(h,high?&x->high:0);
    x->err=GetLastError();
}
static void paths(void){
    for(U i=0;i<6;i++)for(U j=0;j<5;j++){
        Directory *d=&record.dirs[i][j];
        U length=i<2?19:10;
        U cap=j==0?0:j==1?length:j==2?length+1:28;
        d->cap=cap;
        for(U k=0;k<64;++k)d->buf[k]=(B)(0xa9^k);
        void *out=(j==0||j==4)?0:d->buf+4;
        SetLastError(MARK);
        switch(i){
        case 0:d->ret=GetSystemDirectoryA(out,cap);break;
        case 1:d->ret=GetSystemDirectoryW(out,cap);break;
        case 2:d->ret=GetWindowsDirectoryA(out,cap);break;
        case 3:d->ret=GetWindowsDirectoryW(out,cap);break;
        case 4:d->ret=GetSystemWindowsDirectoryA(out,cap);break;
        default:d->ret=GetSystemWindowsDirectoryW(out,cap);
        }
        d->err=GetLastError();
    }
}
void entry(void){
    check(anchor==&record.version,75);
    record.pid=GetCurrentProcessId();
    record.bits=sizeof(H)*8;
    record.version=GetVersion();
    U n;
    H h=CreateFileW(DOC L"challenge.bin",0x80000000u,1,0,3,0,0);
    check(h!=(H)-1,70);
    measure(h,0,1);
    check(ReadFile(h,triples,sizeof(triples),&n,0)&&n==sizeof(triples),71);
    record.bytes=n;
    measure(h,1,0);
    measure(h,2,1);
    check(ReadFile(h,&record.tail,4,&n,0)&&n==4,72);
    check(CloseHandle(h),73);
    measure(h,3,1);
    measure((H)-1,4,1);
    static const char narrow[]={0x41,(char)0xf0,(char)0x9f,(char)0x8c,(char)0x8d,(char)0xc3,(char)0xa9,0,'Z',0};
    static const W wide[]={0x41,0xd83c,0xdf0d,0xe9,0,'Z',0};
    record.lengths[0]=lstrlenA(narrow);
    record.lengths[1]=lstrlenW(wide);
    record.lengths[2]=lstrlenA(narrow+1);
    record.lengths[3]=lstrlenW(wide+1);
    record.lengths[4]=lstrlenA("");
    record.lengths[5]=lstrlenW(L"");
    record.lengths[6]=lstrlenA(0);
    record.lengths[7]=lstrlenW(0);
    record.lengths[8]=lstrlenA(narrow+8);
    record.lengths[9]=lstrlenW(wide+5);
    for(U i=0;i<8299;++i)longA[i]=(B)(1+(i%255));
    for(U i=0;i<4299;++i)longW[i]=(W)((i&1)?0xd83c:0x100);
    record.lengths[10]=lstrlenA((char*)longA);
    record.lengths[11]=lstrlenW(longW);
    for(U i=0;i<COUNT;i++)
        record.math[i]=(U)MulDiv(triples[i][0],triples[i][1],triples[i][2]);
    paths();
    h=CreateFileW(DOC L"report.bin",0x40000000u,0,0,1,0,0);
    check(h!=(H)-1&&WriteFile(h,&record,sizeof(record),&n,0)&&n==sizeof(record)&&CloseHandle(h),74);
    ExitProcess(0);
}



