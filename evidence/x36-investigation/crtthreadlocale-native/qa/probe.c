#include "prefix.h"
typedef struct {const char*s[10];B rule[8];const W*ws[8];} L;
API int _configthreadlocale(int);
API const L*localeconv(void);API const W*__pctype_func(void);
API const char*setlocale(int,const char*);API int *_errno(void);
API U GetCurrentThreadId(void);API U GetExitCodeThread(H,U*);API U WaitForSingleObject(H,U);
API H CreateThread(void*,H,U(*)(void*),void*,U,U*);
static U r[64];static volatile U phase;
static const L *shared,*first;
static const W *table,*one;
static U valid(void){
 const L*c=localeconv();const char*n=setlocale(0,0);const W*t=__pctype_func();
 if(!c||!n||*n!='C'||n[1]||!t||*c->s[0]!='.'||c->s[0][1]||*c->s[1]||c->rule[0]!=127)return 0;
 for(int i=-1;i<256;i++)if(t[i]!=table[i])return 0;
 return (t[65]&1)&&(t[97]&2)&&(t[48]&4)&&!t[255];
}
static U worker(void*p){
 U*a=r+24;
 a[0]=GetCurrentThreadId();a[1]=_configthreadlocale(0);a[2]=localeconv()==shared;a[3]=__pctype_func()==table;a[4]=valid();
 a[5]=_configthreadlocale(1);a[6]=_configthreadlocale(0);
 const L*h=localeconv();const W*t=__pctype_func();
 a[7]=h!=shared&&h!=first;a[8]=t!=table&&t!=one;a[9]=valid();
 __atomic_store_n(&phase,1,__ATOMIC_RELEASE);
 for(U i=0;i<5000&&__atomic_load_n(&phase,__ATOMIC_ACQUIRE)!=2;i++)Sleep(1);
 a[10]=phase;a[11]=_configthreadlocale(0);a[12]=localeconv()==h;a[13]=__pctype_func()==t;
 a[14]=_configthreadlocale(2);a[15]=_configthreadlocale(0);a[16]=valid();a[17]=localeconv()==shared;a[18]=__pctype_func()==table;
 a[19]=_configthreadlocale(1);
 return 46;
}
static U reused(void*p){
 r[44]=_configthreadlocale(0);r[45]=localeconv()==shared;r[46]=__pctype_func()==table;r[47]=valid();return 47;
}
void entry(void){
 InitCommonControls();shared=localeconv();table=__pctype_func();
 r[0]=_configthreadlocale(0);r[1]=valid();r[2]=_configthreadlocale(1);
 first=localeconv();one=__pctype_func();r[3]=first!=shared;r[4]=one!=table;r[5]=valid();
 int *ep=_errno();*ep=0;r[6]=_configthreadlocale(3);r[7]=*ep;r[8]=_configthreadlocale(0);
 *ep=0;r[9]=_configthreadlocale(-1);r[10]=*ep;r[11]=_configthreadlocale(1);
 r[12]=GetCurrentThreadId();H h=CreateThread(0,0,worker,0,0,r+13);
 if(!h)ExitProcess(74);
 for(U i=0;i<5000&&__atomic_load_n(&phase,__ATOMIC_ACQUIRE)!=1;i++)Sleep(1);
 r[14]=phase;r[15]=_configthreadlocale(0);r[16]=first==localeconv();r[17]=one==__pctype_func();r[18]=_configthreadlocale(2);
 r[19]=_configthreadlocale(0);
 __atomic_store_n(&phase,2,__ATOMIC_RELEASE);
 r[20]=WaitForSingleObject(h,30000);r[21]=GetExitCodeThread(h,r+22);CloseHandle(h);
 r[23]=_configthreadlocale(0);
 h=CreateThread(0,0,reused,0,0,r+48);if(!h)ExitProcess(75);
 r[49]=WaitForSingleObject(h,30000);r[50]=GetExitCodeThread(h,r+51);CloseHandle(h);
 H f=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U n=0;
 if(!WriteFile(f,r,sizeof r,&n,0)||n!=sizeof r||!CloseHandle(f))ExitProcess(83);
 ExitProcess(0);
}
