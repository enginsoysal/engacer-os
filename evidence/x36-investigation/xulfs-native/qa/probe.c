#include "prefix.h"
API int *_errno(void);
API U GetFileAttributesW(const W*);
API U GetEnvironmentVariableW(const W*,W*,U);
API int _wopen(const W*,int,...);
API int _write(int,const void*,U);
API int _close(int);
API int _fstat64i32(int,void*);
API int _wstat64(const W*,void*);
API int _wchmod(const W*,int);
API U _getdrives(void);
API int _mkdir(const char*);
API int _wchdir(const W*);
API int _wrmdir(const W*);
API char *_fullpath(char*,const char*,H);
API W *_wgetdcwd(int,W*,int);
API void free(void*);
API int remove(const char*);
API int _putenv_s(const char*,const char*);
API int getenv_s(H*,char*,H,const char*);
static B seed[128]={
#include "seed.h"
};
static U n;static int*ep;static int row[512];
static W wc[512];static char buf[1024];
static B area[80];
static int eq(const W*a,const W*b){if(!a||!b)return 0;while(*a&&*a==*b){a++;b++;}return *a==*b;}
static int eq8(const char*a,const char*b){if(!a||!b)return 0;while(*a&&*a==*b){a++;b++;}return *a==*b;}
static void add(int v){row[n++]=v;}
static void check(const W*path,int fd){
 for(U i=0;i<80;i++)area[i]=165;
 B*p=area+8;
 int rc=path?_wstat64(path,p):_fstat64i32(fd,p);
 add(rc);add(*(W*)(p+6)&0xf180);add(path?(int)*(H*)(p+24):*(int*)(p+20));add(area[7]);add(area[path?64:56]);
}
#define CALL(fn) do { *ep=0;int x=(fn);add(x);add(x<0?*ep:0); }while(0)
#define SUB DOC L"Stream test"
#define FILE8 "C:\\Users\\Owner\\Documents\\Stream test\\sample.dat"
static void env(const char*v,const W*y){
 add(_putenv_s("ENGACER_QA_TEST_CRT634",v));
 for(U i=0;i<3;i++){
    U cap=i==0?0:i==1?3:32;
    H want=999;
    for(U k=0;k<40;k++)area[k]=165;
    add(getenv_s(&want,cap?(char*)area+4:0,cap,"engacer_qa_test_crt634"));add(want);
    for(U k=0;k<40;k++)add(area[k]);
 }
 U len=GetEnvironmentVariableW(L"ENGACER_QA_TEST_CRT634",wc,512);
 add(len);add(*y?eq(wc,y):!len&&GetLastError()==203);
}
void entry(void){
 InitCommonControls();ep=_errno();
 add(_getdrives());add(_wchdir(DOC));
 CALL(_mkdir("Stream test"));CALL(_mkdir("Stream test"));check(L"Stream test",-1);
 add(_wchdir(L"Stream test"));
 for(int k=0;k<=3;k+=3){add(_wgetdcwd(k,wc,512)==wc);add(eq(wc,SUB));}
 *ep=0;add(!_wgetdcwd(0,wc,3));add(*ep);
 W*p=_wgetdcwd(0,0,0);add(eq(p,SUB));if(p)free(p);
 const char*rel="..\\Stream test\\.\\sample.dat";
 add(_fullpath(buf,rel,1024)==buf);add(eq8(buf,FILE8));
 *ep=0;add(!_fullpath(buf,rel,4));add(*ep);
 char*x=_fullpath(0,rel,0);add(eq8(x,FILE8));if(x)free(x);
 int fd=_wopen(L"sample.dat",0x8301,384);add(fd>=3);add(_write(fd,seed,sizeof seed));add(_close(fd));
 fd=_wopen(L"sample.dat",0x8000,0);add(fd>=3);check(0,fd);add(_close(fd));
 CALL(_fstat64i32(fd,buf));CALL(_fstat64i32(-1,buf));check(L"sample.dat",-1);
 CALL(_wchmod(L"sample.dat",256));check(L"sample.dat",-1);add(GetFileAttributesW(L"sample.dat")&1);
 CALL(remove("sample.dat"));CALL(_wchmod(L"sample.dat",384));check(L"sample.dat",-1);add(GetFileAttributesW(L"sample.dat")&1);
 H h=CreateFileW(SUB L"\\sample.dat",0x80000000,1,0,3,0,0);U count=0;
 if(!ReadFile(h,buf,sizeof buf,&count,0)||count!=128||!CloseHandle(h))ExitProcess(74);
 H f=CreateFileW(DOC L"restart.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,buf,count,&count,0)||count!=128||!CloseHandle(f))ExitProcess(76);
 CALL(remove("sample.dat"));CALL(remove("sample.dat"));CALL(_wstat64(L"sample.dat",buf));
 add(_wchdir(DOC));CALL(_wrmdir(L"Stream test"));
 env("CaseTest-123",L"CaseTest-123");env("Y",L"Y");env("",L"");
 f=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(n!=457||!WriteFile(f,row,n*4,&count,0)||count!=n*4||!CloseHandle(f))ExitProcess(82);
 ExitProcess(0);
}
