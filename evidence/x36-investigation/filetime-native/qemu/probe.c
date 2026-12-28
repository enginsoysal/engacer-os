/* Identical source on i386 and x86-64. */
#include "id.h"
typedef unsigned U;
typedef unsigned char B;
typedef unsigned short W;
typedef __UINTPTR_TYPE__ H;
typedef struct {U low,high;} Time;
#define API __declspec(dllimport) __stdcall
API void ExitProcess(U);
API U GetCurrentProcessId(void);
API U WriteFile(H,const void*,U,U*,void*);
API U ReadFile(H,void*,U,U*,void*);
API H CreateFileW(const W*,U,U,void*,U,U,H);
API U CloseHandle(H);
API H GetStdHandle(int);
API U GetTickCount(void);
API U GetLastError(void);
API void SetLastError(U);
API U GetFileTime(H,Time*,Time*,Time*);
API U SetFileTime(H,const Time*,const Time*,const Time*);
#define DOC L"C:\\Users\\Owner\\Documents\\"
#define FNAME DOC DOC_ID
#define R 0x80000000u
#define RW 0xc0000000u
#define BAD ((H)-1)
#define DEFAULT 0x5a5a5a5au
typedef struct {U first;Time t[3];U last,ok,err;} Row;
static struct {Time t[5];B data[7336];} input;
static struct {U pid,bits,existing,count;Row rows[20];B data[7336];} result;
static U * volatile anchor=&result.pid;
static void check(U ok,U err){if(!ok)ExitProcess(err);}
static Row *next(void){
    check(result.count<20,78);
    Row *p=&result.rows[result.count++];
    p->first=p->last=DEFAULT;
    for(U i=0;i<3;i++)p->t[i].low=p->t[i].high=DEFAULT;
    SetLastError(0);return p;
}
static void get(H h,U mask){
    Row *p=next();
    p->ok=GetFileTime(h,(mask&1)?p->t:0,(mask&2)?p->t+1:0,(mask&4)?p->t+2:0);
    p->err=GetLastError();
}
static void set(H h,U mask){
    Row *p=next();
    p->ok=SetFileTime(h,(mask&1)?input.t:0,(mask&2)?input.t+(mask==7?1:3):0,(mask&4)?input.t+(mask==7?2:4):0);
    p->err=GetLastError();
}
static void pause_phase(void){
    static const char message[]="full-closed\n";
    U n;
    check(WriteFile(GetStdHandle(-11),message,sizeof(message)-1,&n,0)&&n==sizeof(message)-1,81);
    U start=GetTickCount();
    do{for(volatile U spin=0;spin<100000u;++spin){}}while((U)(GetTickCount()-start)<3500);
}
void entry(void){
    check(anchor==&result.pid,70);
    result.pid=GetCurrentProcessId();
    result.bits=sizeof(H)*8;
    U n=0;
    H h=CreateFileW(DOC L"challenge.bin",R,1,0,3,0,0);
    check(h!=BAD&&ReadFile(h,&input,sizeof(input),&n,0)&&n==sizeof(input)&&CloseHandle(h),71);
    h=CreateFileW(FNAME,R,1,0,3,0,0);
    result.existing=h!=BAD;
    if(!result.existing){
        h=CreateFileW(FNAME,RW,0,0,1,0,0);
        check(h!=BAD&&WriteFile(h,input.data,sizeof(input.data),&n,0)&&n==sizeof(input.data),72);
        set(h,7);
        get(h,7);
        check(CloseHandle(h),73);
        pause_phase();
        h=CreateFileW(FNAME,RW,0,0,3,0,0);
        check(h!=BAD,74);
        get(h,7);
        set(h,2);
        get(h,7);
        get(h,5);
        check(CloseHandle(h),75);
        get(h,7);
        set(h,4);
        h=CreateFileW(FNAME,R,1,0,3,0,0);
        check(h!=BAD,76);
    }
    get(h,7);
    set(h,4);
    get(h,7);
    get(BAD,7);
    set(BAD,4);
    get(h,2);
    check(ReadFile(h,result.data,sizeof(result.data),&n,0)&&n==sizeof(result.data),77);
    get(h,7);
    check(CloseHandle(h),79);
    h=CreateFileW(result.existing?DOC L"cold.bin":DOC L"report.bin",0x40000000u,0,0,1,0,0);
    check(h!=BAD&&WriteFile(h,&result,sizeof(result),&n,0)&&n==sizeof(result)&&CloseHandle(h),80);
    ExitProcess(0);
}

