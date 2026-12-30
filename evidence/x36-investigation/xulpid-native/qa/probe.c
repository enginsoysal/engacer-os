#include "prefix.h"
API U GetModuleFileNameW(H,W*,U);
API U CreateProcessW(const W*,W*,void*,void*,U,U,void*,const W*,void*,void*);
API const W*GetCommandLineW(void);
API U WaitForSingleObject(H,U);
API U GetExitCodeProcess(H,U*);
API H GetCurrentThread(void);
API U GetProcessIdOfThread(H);
API U GetNamedPipeServerProcessId(H,U*);
API H CreateNamedPipeW(const W*,U,U,U,U,U,U,void*);
static U r[128],si[26]={104},n;
static struct {H p,t;U pid,tid;} pi;
static W path[512],cmd[768];
static B seed[128]={
#include "seed.h"
};
static U append(U i,const W*s){while(*s)cmd[i++]=*s++;return i;}
#define PIPE L"\\\\.\\pipe\\ProbePid36"
#define add(v) r[n++]=(U)(v)
void entry(void){
 InitCommonControls();
 U child=0;
 for(const W*c=GetCommandLineW();*c;c++)if(*c=='#')child=1;
 add(child);add(GetCurrentProcessId());add(GetProcessIdOfThread(GetCurrentThread()));
 add(GetProcessIdOfThread(0));add(GetLastError());
 U id=0xabcd;add(GetNamedPipeServerProcessId(0,&id));add(GetLastError());add(id);
 H pipe=child?CreateFileW(PIPE,0xc0000000,0,0,3,0,0):CreateNamedPipeW(PIPE,3,0,1,512,512,0,0);
 add(pipe!=~(H)0);
 if(!child){
  add(GetNamedPipeServerProcessId(pipe,&id));add(GetLastError());add(id);
  if(!GetModuleFileNameW(0,path,512))ExitProcess(74);
  append(append(append(0,L"\""),path),L"\" #child");
  add(CreateProcessW(path,cmd,0,0,0,0,0,0,si,&pi));add(pi.pid);add(!!pi.tid);
  add(GetProcessIdOfThread(pi.t));add(WaitForSingleObject(pi.p,0));
  for(U i=0;i<2000&&!GetNamedPipeServerProcessId(pipe,&id);i++){
   if(!WaitForSingleObject(pi.p,0))break;
   Sleep(10);
  }
 }
 id=0xabcd;add(GetNamedPipeServerProcessId(pipe,&id));add(id);add(GetNamedPipeServerProcessId(pipe,0));add(GetLastError());
 U amt=0;
 if(child){
  add(WriteFile(pipe,seed,128,&amt,0));add(amt);
  add(ReadFile(pipe,r+64,128,&amt,0));add(amt);
 }else{
  add(ReadFile(pipe,r+64,128,&amt,0));add(amt);
  for(U i=0;i<128;i++)seed[i]=((B*)(r+64))[i]^0xd9;
  add(WriteFile(pipe,seed,128,&amt,0));add(amt);
  add(WaitForSingleObject(pi.p,60000));
  U code=0;add(GetExitCodeProcess(pi.p,&code));add(code);
  add(GetProcessIdOfThread(pi.t));add(CloseHandle(pi.t));
  add(GetProcessIdOfThread(pi.t));add(GetLastError());add(CloseHandle(pi.p));
 }
 add(CloseHandle(pipe));id=0xabcd;add(GetNamedPipeServerProcessId(pipe,&id));add(GetLastError());add(id);
 r[63]=n;
 H t=CreateFileW(child?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(t,r,sizeof r,&amt,0)||amt!=sizeof r||!CloseHandle(t))ExitProcess(83);
 ExitProcess(0);
}
