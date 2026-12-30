#include "prefix.h"
API int *_errno(void);API void free(void*);
API U CreateDirectoryW(const W*,void*);
API int _wchdir(const W*);API int _wrmdir(const W*);
API W*_wfullpath(W*,const W*,H);API U wcstoul(const W*,W**,int);
static U row[256],i;static W store[80];static int*ep;
static void parse(const W*t,int base){
 W*end=(W*)123;*ep=0;row[i++]=wcstoul(t,&end,base);
 row[i++]=!end?0xffffffff:end==(W*)123?0xfffffffe:(U)(end-t);row[i++]=*ep;
}
static U same(const W*s,const W*t){if(!s||!t)return 0;while(*s&&*s==*t){s++;t++;}return *s==*t;}
static void path(const W*arg,const W*want,U cap,U alloc){
 for(U j=0;j<80;j++)store[j]=0xa55a;
 *ep=0;W*d=store+1;W*p=_wfullpath(alloc?0:d,arg,cap);
 row[i++]=*ep;row[i++]=want?same(p,want):!p;
 row[i++]=alloc?p!=0:want?p==d:!p;
 row[i++]=store[0]==0xa55a&&d[cap]==0xa55a;
 if(alloc)free(p);
}
#define SUB DOC L"Path36"
#define TARGET SUB L"\\Q\u03a9.txt"
void entry(void){
 InitCommonControls();ep=_errno();
#include "cases.inc"
 row[252]=i;i=180;
 row[i++]=CreateDirectoryW(SUB,0);row[i++]=_wchdir(SUB);
 path(L".\\Q\u03a9.txt",TARGET,70,0);
 path(L"x\\..\\Q\u03a9.txt",TARGET,70,0);
 path(DOC L"Path36\\..\\ok",DOC L"ok",70,0);
 path(L"..\\outside",DOC L"outside",70,0);
 path(L"Q\u03a9.txt",TARGET,sizeof(TARGET)/2,0);
 path(TARGET,0,sizeof(TARGET)/2-1,0);
 path(TARGET,0,0,0);
 path(TARGET,TARGET,0,1);
 path(0,SUB,70,0);path(L"",SUB,70,0);
 path(L".\\Q\u03a9.txt",TARGET,1,1);
 row[i++]=_wchdir(DOC);row[i++]=_wrmdir(SUB);
 row[253]=i;
 H f=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U n=0;
 if(!WriteFile(f,row,sizeof row,&n,0)||n!=sizeof row||!CloseHandle(f))ExitProcess(83);
 ExitProcess(0);
}
