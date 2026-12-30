#include "prefix.h"
API U GetModuleFileNameW(H,W*,U);
API U CreateProcessW(const W*,W*,void*,void*,U,U,void*,const W*,void*,void*);
API const W*GetCommandLineW(void);
API U WaitForSingleObject(H,U);
API U GetExitCodeProcess(H,U*);
API H CreateThread(void*,H,U(*)(void*),void*,U,U*);
API U GetCurrentThreadId(void);
API H LocalFree(H);
API U AllocateLocallyUniqueId(H*);
API U ConvertSidToStringSidA(const B*,char**);
static U r[1280],si[26]={104};
static struct {H p,t;U pid,tid;} pi;
static W path[512],cmd[768];
static const B sid[9][80]={
#include "cases.h"
};
static U append(U i,const W*s){while(*s)cmd[i++]=*s++;return i;}
static U worker(void*p){
 U j=(U)(H)p;
 r[8+j]=GetCurrentThreadId();
 for(U i=0;i<80;i++)if(AllocateLocallyUniqueId((H*)(r+768)+80*j+i))r[12+j]++;
 return 0;
}
void entry(void){
 InitCommonControls();
 U child=0;
 for(const W*c=GetCommandLineW();*c;c++)if(*c=='#')child=1;
 r[0]=child;r[1]=GetCurrentProcessId();
 if(!child){
  if(!GetModuleFileNameW(0,path,512))ExitProcess(74);
  append(append(append(0,L"\""),path),L"\" #child");
  if(!CreateProcessW(path,cmd,0,0,0,0,0,0,si,&pi))ExitProcess(75);
  r[2]=pi.pid;r[3]=pi.tid;
 }
 U tid1=0,tid2=0;
 H a=CreateThread(0,0,worker,(void*)1,0,&tid1);
 H b=CreateThread(0,0,worker,(void*)2,0,&tid2);
 worker(0);
 if(!a||!b||WaitForSingleObject(a,30000)||WaitForSingleObject(b,30000)||!CloseHandle(a)||!CloseHandle(b))ExitProcess(80);
 r[4]=tid1;r[5]=tid2;
 SetLastError(0);r[6]=AllocateLocallyUniqueId(0);r[7]=GetLastError();
 for(U i=0;i<9;i++){
  char*p=0;U*z=r+32+i*80;SetLastError(0);
  z[0]=ConvertSidToStringSidA(sid[i],&p);
  if(!z[0])z[1]=GetLastError();
  z[2]=p!=0;
  if(p&&z[0]){U j=0;for(;j<256&&p[j];j++)((B*)(z+4))[j]=p[j];z[3]=j;z[68]=!!LocalFree((H)p);}
 }
 if(!child){
  if(WaitForSingleObject(pi.p,60000)||!GetExitCodeProcess(pi.p,r+16)||r[16]!=23||!CloseHandle(pi.t)||!CloseHandle(pi.p))ExitProcess(81);
 }
 U bytes=0;
 H t=CreateFileW(child?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(t,r,sizeof r,&bytes,0)||bytes!=sizeof r||!CloseHandle(t))ExitProcess(83);
 ExitProcess(child?23:0);
}
