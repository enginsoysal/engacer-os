#include "prefix.h"
API U GetModuleFileNameW(H,W*,U);
API U CreateProcessW(const W*,W*,void*,void*,U,U,void*,const W*,void*,void*);
API const W*GetCommandLineW(void);
API U WaitForSingleObject(H,U);
API U GetExitCodeProcess(H,U*);
API U SetConsoleTitleW(const W*);
API U GetConsoleTitleW(W*,U);
API U AttachConsole(U);
API U FreeConsole(void);
API U AllocConsole(void);
static U r[512],si[26]={104},n;
static struct {H p,t;U pid,tid;} pi;
static W path[512],cmd[768],title[64];
static B seed[128]={
#include "seed.h"
};
static U append(U i,const W*s){while(*s)cmd[i++]=*s++;return i;}
#define add(v) r[n++]=(U)(v)
static void readtitle(void){
 for(U i=0;i<64;i++)title[i]=0x1234;
 add(GetConsoleTitleW(title,64));
 for(U i=0;i<9;i++)add(title[i]);
}
void entry(void){
 InitCommonControls();
 U parent=0;
 for(const W*c=GetCommandLineW();*c;c++)if(*c=='#')for(++c;*c;c++)parent=parent*10+*c-48;
 W a[]=L"Main A\u00f1",b[]=L"User B\u03a9";
 a[4]=65+seed[2]%26;b[4]=65+seed[3]%26;
 U pid=GetCurrentProcessId();add(pid);
 if(parent){
   add(parent);add(!GetStdHandle(-11));add(AttachConsole(~0u));readtitle();
   add(SetConsoleTitleW(b));H h=GetStdHandle(-11);add(h!=0&&h!=~(H)0);
   U bytes=0;add(WriteFile(h,"child-output-36\n",16,&bytes,0));add(bytes);
   add(AttachConsole(~0u));add(GetLastError());add(FreeConsole());
   add(AttachConsole(0x765432));add(GetLastError());
   add(AllocConsole());add(SetConsoleTitleW(L"OwnOnly"));readtitle();add(FreeConsole());
   add(AttachConsole(parent));readtitle();
 }else{
   add(SetConsoleTitleW(a));readtitle();
   if(!GetModuleFileNameW(0,path,512))ExitProcess(74);
   U i=append(append(append(0,L"\""),path),L"\" #"),j=i;
   while(pid){cmd[i++]=48+pid%10;pid/=10;}
   for(U k=i-1;k>j;k--,j++){W v=cmd[k];cmd[k]=cmd[j];cmd[j]=v;}
   add(CreateProcessW(path,cmd,0,0,0,0x28,0,0,si,&pi));add(pi.pid);
   add(WaitForSingleObject(pi.p,23000));U rc=0;add(GetExitCodeProcess(pi.p,&rc));add(rc);
   add(CloseHandle(pi.p));add(CloseHandle(pi.t));readtitle();
 }
 r[511]=n;
 H t=CreateFileW(parent?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);U count=0;
 if(!WriteFile(t,r,sizeof r,&count,0)||count!=sizeof r||!CloseHandle(t))ExitProcess(82);
 ExitProcess(parent?63:0);
}
