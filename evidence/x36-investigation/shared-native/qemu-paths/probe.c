/* Identical application source and random challenge for i386 and x86-64. */
#include "id.h"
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
API H GetCurrentProcess(void);
API U GetExitCodeProcess(H,U*);
API U CreateDirectoryW(const W*,void*);
API U RemoveDirectoryW(const W*);
API U GetFileAttributesW(const W*);
API U SetFileAttributesW(const W*,U);
API U DeleteFileW(const W*);
API U MoveFileW(const W*,const W*);
API U MoveFileExW(const W*,const W*,U);
#define DOC L"C:\\Users\\Owner\\Documents\\"
#define ROOT DOC DIR_ID
#define SUB ROOT L"\\work"
#define SRC SUB L"\\source.bin"
#define DST SUB L"\\renamed.bin"
#define KEEP ROOT L"\\kept.bin"
#define TEMP ROOT L"\\discard.bin"
#define MARK 0x4ab251edu
typedef struct {U ret,err,value;} Result;
static struct {U pid,bits,count;Result row[48]; B captures[6][512];} out;
static U * volatile anchor=&out.pid;
static B challenge[1024];
static U code;
static void check(U ok,U err){if(!ok)ExitProcess(err);}
static void measure(U v){
    U e=GetLastError();
    check(out.count<48,79);
    out.row[out.count].ret=v;
    out.row[out.count].err=e;
    out.row[out.count++].value=code;
}
#define M(expr) do{code=MARK;SetLastError(0);measure((U)(expr));}while(0)
static void readback(const W *path,B *dst,U size){
    H h=CreateFileW(path,0x80000000u,1,0,3,0,0);
    U n;
    check(h!=(H)-1&&ReadFile(h,dst,size,&n,0)&&n==size&&CloseHandle(h),71);
}
static void put(const W *path,const void *data,U size){
    H h=CreateFileW(path,0x40000000u,0,0,1,0,0);
    U n;
    check(h!=(H)-1&&WriteFile(h,data,size,&n,0)&&n==size&&CloseHandle(h),72);
}
void entry(void){
    check(anchor==&out.pid,70);
    out.pid=GetCurrentProcessId();
    out.bits=sizeof(H)*8;
    readback(DOC L"challenge.bin",challenge,sizeof(challenge));
    H self=GetCurrentProcess();
    M(self==(H)-1);
    M(GetExitCodeProcess(self,&code));
    M(GetExitCodeProcess(self,0));
    M(GetExitCodeProcess(0,&code));
    M(GetFileAttributesW(ROOT));
    M(CreateDirectoryW(ROOT,0));
    M(CreateDirectoryW(ROOT,0));
    M(GetFileAttributesW(ROOT));
    M(CreateDirectoryW(SUB,0));
    M(DeleteFileW(SUB));
    put(SRC,challenge,512);
    put(KEEP,challenge+512,512);
    M(RemoveDirectoryW(SUB));
    M(GetFileAttributesW(SRC));
    M(SetFileAttributesW(SRC,1));
    M(GetFileAttributesW(SRC));
    M(DeleteFileW(SRC));
    readback(SRC,out.captures[0],512);
    M(SetFileAttributesW(SRC,2));
    M(MoveFileW(SRC,DST));
    M(GetFileAttributesW(SRC));
    M(GetFileAttributesW(DST));
    M(MoveFileW(DST,KEEP));
    M(MoveFileExW(DST,KEEP,0));
    readback(DST,out.captures[1],512);
    readback(KEEP,out.captures[2],512);
    M(MoveFileExW(DST,TEMP,0));
    M(GetFileAttributesW(DST));
    M(GetFileAttributesW(TEMP));
    M(RemoveDirectoryW(SUB));
    M(RemoveDirectoryW(SUB));
    M(SetFileAttributesW(KEEP,1));
    M(MoveFileExW(TEMP,KEEP,1));
    readback(TEMP,out.captures[3],512);
    readback(KEEP,out.captures[4],512);
    M(SetFileAttributesW(KEEP,128));
    M(MoveFileExW(TEMP,KEEP,1));
    M(GetFileAttributesW(TEMP));
    M(GetFileAttributesW(KEEP));
    readback(KEEP,out.captures[5],512);
    put(TEMP,challenge+512,512);
    M(DeleteFileW(TEMP));
    M(DeleteFileW(TEMP));
    M(GetFileAttributesW(TEMP));
    M(SetFileAttributesW(TEMP,1));
    M(MoveFileW(TEMP,ROOT L"\\void.bin"));
    M(RemoveDirectoryW(ROOT));
    M(GetExitCodeProcess(self,&code));
    put(DOC L"report.bin",&out,sizeof(out));
    ExitProcess(0);
}


