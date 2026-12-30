#include "prefix.h"
API U GetSecurityInfo(H,U,U,void*,void*,U**,void*,U**);
API U SetSecurityInfo(H,U,U,void*,void*,U*,void*);
API H LocalFree(H);
static const B seed[128]={
#include "seed.h"
};
static U out[256],n;
static H open_test(U access){return CreateFileW(DOC L"restart.bin",access,7,0,3,0,0);}
static void add(U u){out[n++]=u;}
static void get(H handle,U type,U info){
 U*descriptor=0,*acl=0;
 U rc=GetSecurityInfo(handle,type,info,0,0,&acl,0,&descriptor);
 add(rc);
 if(!rc&&descriptor){
  add(!acl?descriptor[4]==0:acl==descriptor+5&&descriptor[4]==20);
  for(U i=0;i<5;i++)add(descriptor[i]);
  if(acl)for(U i=0;i<12;i++)add(acl[i]);
  add(!LocalFree((H)descriptor));
 }
}
static void denied(U access){
 SetLastError(0);H h=open_test(access);add(h==~(H)0);add(GetLastError());if(h!=~(H)0)CloseHandle(h);
}
static U empty[2]={0x00080002,0};
static U set(H h,U info,U*p){return SetSecurityInfo(h,1,info,0,0,p,0);}
void entry(void){
 InitCommonControls();U nw=0;
 H f=CreateFileW(DOC L"restart.bin",0x40000000,7,0,1,0,0);
 if(!WriteFile(f,seed,128,&nw,0)||nw!=128||!CloseHandle(f))ExitProcess(81);
 Sleep(900);
 H none=open_test(0);add(none!=~(H)0);get(none,1,4);add(set(none,4,0));add(CloseHandle(none));
 H rd=open_test(0x20000);add(rd!=~(H)0);get(rd,1,4);add(set(rd,4,empty));get(rd,1,1);
 B b=0;SetLastError(0);add(ReadFile(rd,&b,1,&nw,0));add(GetLastError());
 add(CloseHandle(rd));get(rd,1,4);
 H wr=open_test(0x40000);add(wr!=~(H)0);get(wr,1,4);add(set(wr,1,empty));
 SetLastError(0);add(WriteFile(wr,seed,1,&nw,0));add(GetLastError());
 add(set(wr,4,empty));add(CloseHandle(wr));add(set(wr,4,0));
 Sleep(2100);
 denied(0x80000000);denied(0x40000000);
 rd=open_test(0x20000);add(rd!=~(H)0);get(rd,1,4);add(CloseHandle(rd));
 wr=open_test(0x40000);add(wr!=~(H)0);add(set(wr,4,0));add(CloseHandle(wr));
 Sleep(1550);
 rd=open_test(0x20000);add(rd!=~(H)0);get(rd,1,4);add(CloseHandle(rd));
 f=open_test(0x80000000);add(f!=~(H)0);add(ReadFile(f,out+128,128,&nw,0));add(nw);add(CloseHandle(f));
 H w=open_test(0x40000000);add(w!=~(H)0);add(CloseHandle(w));
 out[127]=n;
 H t=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U written=0;
 if(!WriteFile(t,out,sizeof out,&written,0)||written!=sizeof out||!CloseHandle(t))ExitProcess(82);
 ExitProcess(0);}

