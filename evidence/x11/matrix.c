#include <stdint.h>
typedef uint64_t H;
typedef uint16_t W;
typedef unsigned U;
typedef struct {H p,t; U pid,tid;} PI;
#define API __declspec(dllimport)
API H CreateFileW(const W*,U,U,void*,U,U,H);
API int WriteFile(H,const void*,U,U*,void*);
API int ReadFile(H,void*,U,U*,void*);
API int CloseHandle(H);
API U GetLastError(void);
API void SetLastError(U);
API W* GetCommandLineW(void);
API int CreateProcessW(const W*,W*,void*,void*,int,U,void*,const W*,void*,PI*);
API U GetCurrentProcessId(void);
API U GetModuleFileNameW(H,W*,U);
static W app[512];
API U GetProcessId(H);
API U GetThreadId(H);
API U WaitForSingleObject(H,U);
API int GetExitCodeProcess(H,U*);
API int TerminateProcess(H,U);
API void Sleep(U);
API void ExitProcess(U);
static U logbuf[512],at,err;
static W path[]=L"C:\\Users\\Owner\\Documents\\NONCEi0";
static void tag(char c,U id){path[sizeof(path)/2-3]=c;path[sizeof(path)/2-2]='0'+id;}
static int file(char c,U id,U *data,U n,int wr){
 tag(c,id);
 H h=CreateFileW(path,wr?0x40000000:0x80000000,3,0,wr?1:3,128,0);
 if(h==UINT64_MAX){err=GetLastError();return 0;}
 U size=0;
 int ok=wr?WriteFile(h,data,n,&size,0):ReadFile(h,data,n,&size,0);
 err=GetLastError();
 return CloseHandle(h)&&ok&&size==n;
}
static void fail(U e){
 logbuf[at++]=e;logbuf[at++]=err;
 file('l',0,logbuf,4*at,1); ExitProcess(e);
}
static U buf[4096];
static void worker(U i){
 U a[2]={GetCurrentProcessId(),0};
 if(!file('i',i,buf,sizeof(buf),0))ExitProcess(51);
 for(int j=0;j<4096;j++)a[1]+=buf[j];
 if(!file('r',i,a,8,1))ExitProcess(52);
 U gate=0;
 if(i<COUNT){
  for(int j=0;j<1200;j++){
   if(file('g',0,&gate,4,0))break;
   if(err==1117)ExitProcess(1117);
   Sleep(50);
  }
  if(gate!=0x12345678)ExitProcess(53);
 }
 for(int j=1;j<4096;j++)buf[j]+=buf[j-1];
 if(!file('o',i,buf,sizeof(buf),1))ExitProcess(54);
 ExitProcess(10+i);
}
static PI p[9];
#define R(x) (logbuf[at++]=(U)(x))
API int K32EnumProcesses(U*,U,U*);
API H CreateToolhelp32Snapshot(U,U);
API int Process32FirstW(H,void*);
API int Process32NextW(H,void*);
static void inventory(void){
 U ids[16],used=0;
 R(K32EnumProcesses(ids,sizeof(ids),&used));R(used);
 for(U j=0;j<used/4&&j<16;j++)R(ids[j]);
 H snap=CreateToolhelp32Snapshot(2,0);
 U entry[142];entry[0]=568;
 int valid=Process32FirstW(snap,entry);
 for(U j=0;valid&&j<16;j++){
  R(entry[2]);R(entry[8]);
  valid=Process32NextW(snap,entry);
 }
 R(GetLastError());R(CloseHandle(snap));
}
static void spawn(U i){
 U si[26]={104};
 W cmd[]=L"probe.exe #0";cmd[11]+=i;
 if(!CreateProcessW(app,cmd,0,0,0,0,0,0,si,p+i)){
  err=GetLastError();fail(60+i);
 }
 R(p[i].pid);R(p[i].tid);R(GetProcessId(p[i].p));R(GetThreadId(p[i].t));
}
static void alive(U i){
 U code=99;R(WaitForSingleObject(p[i].p,0));R(GetExitCodeProcess(p[i].p,&code));R(code);
}
static void finish(U i){
 U code=99;H h=p[i].p;
 R(WaitForSingleObject(h,90000));R(GetExitCodeProcess(h,&code));R(code);
 R(CloseHandle(p[i].t));R(CloseHandle(h));
 SetLastError(999);R(GetExitCodeProcess(h,&code));R(GetLastError());
 SetLastError(999);R(WaitForSingleObject(h,0));R(GetLastError());
}
void entry(void);
void* volatile relocation_anchor=&entry;
void entry(void){
 W *s=GetCommandLineW();
 while(*s){if(*s=='#')worker(s[1]-'0');s++;}
 if(!GetModuleFileNameW(0,app,512))ExitProcess(49);
 R(GetCurrentProcessId());
 for(U i=0;i<COUNT;i++)spawn(i);
 for(U i=0;i<COUNT;i++){
  U a[2];
  for(U j=0;;j++){
   if(file('r',i,a,8,0))break;
   if(err==1117||j>=900||WaitForSingleObject(p[i].p,0)==0){alive(i);fail(70+i);}
   Sleep(50);
  }
  R(a[0]);R(a[1]);
 }
 for(U i=0;i<COUNT;i++)alive(i);
 inventory();
 if(COUNT==3||COUNT==6){
  U si[26]={104};
  PI reject={0};
  W cmd[]=L"probe.exe #8";
  SetLastError(999);
  R(CreateProcessW(app,cmd,0,0,0,0,0,0,si,&reject));
  R(GetLastError());R(reject.p);R(reject.t);R(reject.pid);R(reject.tid);
 }
 if(!TerminateProcess(p[2].p,77)){err=GetLastError();fail(80);}
 finish(2);inventory();
 for(U i=0;i<COUNT;i++)if(i!=2)alive(i);
 spawn(COUNT);finish(COUNT);
 U gate=0x12345678;
 if(!file('g',0,&gate,4,1))fail(81);
 for(U i=0;i<COUNT;i++)if(i!=2)finish(i);
 inventory();
 if(!file('l',0,logbuf,4*at,1))ExitProcess(82);
 ExitProcess(0);
}


