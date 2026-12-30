#include "prefix.h"
API H CreateTransaction(void*,void*,U,U,U,U,const W*);
API U CommitTransaction(H);
API U RollbackTransaction(H);
API U GetTransactionInformation(H,U*,U*,U*,U*,U,W*);
API U GetTransactionId(H,U*);
static U out[512],n;
static void add(U u){out[n++]=u;}
static void result(U rc){U err=GetLastError();add(!!rc);add(rc?0:err);}
static void info(H h){
 U outcome=0xffff,level=0xffff,flags=0xffff,timeout=0xfffe;
 SetLastError(0);
 U rc=GetTransactionInformation(h,&outcome,&level,&flags,&timeout,0,0);
 result(rc);if(rc){add(outcome);add(level);add(flags);add(timeout);}
}
static void commit(H h){SetLastError(0);result(CommitTransaction(h));}
static void rollback(H h){SetLastError(0);result(RollbackTransaction(h));}
static U same(const U*a,const U*b){return a[0]==b[0]&&a[1]==b[1]&&a[2]==b[2]&&a[3]==b[3];}
#ifdef HOST
__declspec(dllexport)
#endif
U* run(void){
 H a=CreateTransaction(0,0,0,0,0,0,0),b=CreateTransaction(0,0,0,0,0,0,0);
 U x[4]={0},y[4]={0},z[4]={0},empty[4]={0};
 add(a&&a!=~(H)0);add(b&&b!=~(H)0);add(a!=b);
 if(!out[0]||!out[1])return out;
 result(GetTransactionId(a,x));result(GetTransactionId(b,y));
 add(!same(x,empty));add(!same(y,empty));add(!same(x,y));
 info(a);info(b);commit(a);info(a);info(b);commit(a);rollback(a);
 result(GetTransactionId(a,z));add(same(x,z));rollback(b);info(b);commit(b);rollback(b);
 result(CloseHandle(a));info(a);result(CloseHandle(b));info(b);
 H d=CreateTransaction(0,0,0,0,0,250,0);add(d&&d!=~(H)0);if(!d||d==~(H)0)return out;
 info(d);Sleep(1300);info(d);commit(d);info(d);result(CloseHandle(d));
 out[511]=n;return out;
}
#ifndef HOST
void entry(void){InitCommonControls();run();
 H f=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U written=0;
 if(!WriteFile(f,out,sizeof out,&written,0)||written!=sizeof out||!CloseHandle(f))ExitProcess(82);
 ExitProcess(0);}
#endif
