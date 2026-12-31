#include "prefix.h"
API H GetCurrentProcess(void);
API U GetModuleFileNameW(H,W*,U);
API U CreateProcessW(const W*,W*,void*,void*,U,U,void*,const W*,void*,void*);
API const W*GetCommandLineW(void);
API U WaitForSingleObject(H,U);
API U GetExitCodeProcess(H,U*);
API H OpenFileMappingW(U,U,const W*);
API H CreateFileMappingW(H,void*,U,U,U,const W*);
API volatile U* MapViewOfFile(H,U,U,U,H);
API U UnmapViewOfFile(volatile U*);
API U SetPriorityClass(H,U);
API U GetPriorityClass(H);
static U r[512],si[26]={104},n;
static struct {H p,t;U pid,tid;} pi;
static W path[512],cmd[768];
static B seed[128]={
#include "seed.h"
};
static U append(U i,const W*s){while(*s)cmd[i++]=*s++;return i;}
#define NAME L"QAPriorityShare36"
#define add(v) r[n++]=(U)(v)
static U levels[]={64,0x4000,32,0x8000,128,64};
void entry(void){
 InitCommonControls();
 U child=0;
 for(const W*c=GetCommandLineW();*c;c++)if(*c=='#')child=1;
 H self=GetCurrentProcess(),map=child?OpenFileMappingW(2,0,NAME):CreateFileMappingW(~(H)0,0,4,0,4096,NAME);
 volatile U*p=MapViewOfFile(map,2,0,0,4096);
 if(!p)ExitProcess(74);
 if(child){
   p[0]=GetCurrentProcessId();
   while(!p[1]){p[3]=GetPriorityClass(self);p[2]++;Sleep(0);}
   ExitProcess(92);
 }
 add(GetPriorityClass(self));add(SetPriorityClass(self,0x4000));add(GetPriorityClass(self));add(SetPriorityClass(self,32));
 add(SetPriorityClass(self,256));add(GetLastError());add(SetPriorityClass(self,11));add(GetLastError());add(GetPriorityClass(self));
 add(SetPriorityClass(0x1234,32));add(GetLastError());add(GetPriorityClass(0x1234));add(GetLastError());
 if(!GetModuleFileNameW(0,path,512))ExitProcess(75);
 append(append(append(0,L"\""),path),L"\" #child");
 add(CreateProcessW(path,cmd,0,0,0,0,0,0,si,&pi));add(pi.pid);
 for(U i=0;i<1000&&!p[0];i++)Sleep(10);
 add(p[0]);add(GetCurrentProcessId());add(GetPriorityClass(pi.p));
 for(U j=0;j<6;j++){
    add(SetPriorityClass(pi.p,levels[j]));add(GetPriorityClass(pi.p));
    for(U i=0;i<10;i++)Sleep(0);
    add(p[3]);U start=p[2];
    for(U i=0;i<60+(seed[19]&3);i++){GetPriorityClass(self);Sleep(0);}
    add(p[2]-start);
 }
 p[1]=1;add(WaitForSingleObject(pi.p,15000));U rc=0;add(GetExitCodeProcess(pi.p,&rc));add(rc);
 add(CloseHandle(pi.p));add(CloseHandle(pi.t));add(UnmapViewOfFile(p));add(CloseHandle(map));r[511]=n;
 H t=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U count=0;
 if(!WriteFile(t,r,sizeof r,&count,0)||count!=sizeof r||!CloseHandle(t))ExitProcess(82);
 ExitProcess(0);
}
