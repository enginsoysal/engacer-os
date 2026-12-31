#include "prefix.h"
API U GetModuleFileNameW(H,W*,U);
API U CreateProcessW(const W*,W*,void*,void*,U,U,void*,const W*,void*,void*);
API const W*GetCommandLineW(void);
API U WaitForSingleObject(H,U);
API U GetExitCodeProcess(H,U*);
API H CreateEventW(void*,U,U,const W*);
API U ResumeThread(H);
API U K32GetPerformanceInfo(void*,U);
API U GlobalMemoryStatusEx(void*);
API void *VirtualAlloc(void*,H,U,U);
API U VirtualFree(void*,H,U);
static U r[512],si[26]={104},n;
static struct {H p,t;U pid,tid;} pi;
static W path[512],cmd[768];
static B seed[128]={
#include "seed.h"
};
static U append(U i,const W*s){while(*s)cmd[i++]=*s++;return i;}
#define add(v) r[n++]=(U)(v)
static void snap(U step){
 U *s=r+64+step*48;s[26]=0x1234;s[28]=64;s[44]=0x3232;
 add(K32GetPerformanceInfo(s,104));add(GlobalMemoryStatusEx(s+28));
}
void entry(void){
 InitCommonControls();
 for(const W*c=GetCommandLineW();*c;c++)if(*c=='#')ExitProcess(63);
 r[33]=0x7654321;add(K32GetPerformanceInfo(r+32,103));add(GetLastError());
 snap(0);
 volatile B*b=VirtualAlloc(0,4194304,0x3000,4);if(!b)ExitProcess(81);
 for(U j=0;j<1024;j++)b[j*4096]=seed[j%128];
 snap(1);U mismatches=0;
 for(U j=0;j<1024;j++)mismatches+=b[j*4096]!=seed[j%128];add(mismatches);
 add(VirtualFree((void*)b,0,0x8000));snap(2);
 H e1=CreateEventW(0,1,0,0),e2=CreateEventW(0,0,0,0);add(!!e1&&!!e2&&e1!=e2);snap(3);
 if(!GetModuleFileNameW(0,path,512))ExitProcess(74);
 append(append(append(0,L"\""),path),L"\" #child");
 add(CreateProcessW(path,cmd,0,0,0,4,0,0,si,&pi));snap(4);
 add(ResumeThread(pi.t));add(WaitForSingleObject(pi.p,23000));U rc=0;add(GetExitCodeProcess(pi.p,&rc));add(rc);
 add(CloseHandle(pi.p));add(CloseHandle(pi.t));add(CloseHandle(e1));add(CloseHandle(e2));snap(5);
 r[511]=n;
 H t=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U count=0;
 if(!WriteFile(t,r,sizeof r,&count,0)||count!=sizeof r||!CloseHandle(t))ExitProcess(82);
 ExitProcess(0);
}
