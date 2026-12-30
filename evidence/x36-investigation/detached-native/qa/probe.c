#include "prefix.h"
API U GetModuleFileNameW(H,W*,U);
API U CreateProcessW(const W*,W*,void*,void*,U,U,void*,const W*,void*,void*);
API U WaitForSingleObject(H,U);
API U GetExitCodeProcess(H,U*);
API U AllocConsole(void);
API U CreatePipe(H*,H*,void*,U);
static U r[128];
static void save(const W*path,U size){
 U n=0;H f=CreateFileW(path,0x40000000,0,0,1,0,0);
 if(!WriteFile(f,r,size,&n,0)||n!=size||!CloseHandle(f))ExitProcess(83);
}
#if CHILD
void entry(void){
 r[0]=sizeof(H);r[1]=GetCurrentProcessId();
 for(U i=0;i<3;i++){H h=GetStdHandle(-10-i);r[2+i]=h!=0&&h!=(H)-1;r[5+i]=!h;}
 r[8]=WriteFile(GetStdHandle(-11),"Probe",5,r+9,0);
#ifdef _WIN64
 r[10]=AllocConsole();if(!r[10])r[11]=GetLastError();
 for(U i=0;i<3;i++){H h=GetStdHandle(-10-i);r[12+i]=h!=0&&h!=(H)-1;}
 r[15]=WriteFile(GetStdHandle(-11),"Alloc",5,r+16,0);
#endif
 W dst[]=DOC L"d0.bin";dst[sizeof(dst)/2-6]='0'+r[1]%10;
 save(dst,80);ExitProcess(sizeof(H)*5);
}
#else
static U si[26]={104};
static struct {H p,t;U pid,tid;} pi;
static W path[512],cmd[768];
static struct {U size;void*security;U inherit;} sa={24,0,1};
void entry(void){
 InitCommonControls();
 U at=GetModuleFileNameW(0,path,512);while(at&&path[at-1]!='\\')at--;
 if(!at||at>450)ExitProcess(82);
 for(U i=0;i<8;i++){
  U *a=r+i*16;const W *s=i%2?L"c32.exe":L"c64.exe";U j=at;
  while(*s)path[j++]=*s++;
  path[j]=0;cmd[0]='"';for(U k=0;k<j;k++)cmd[k+1]=path[k];cmd[j+1]='"';cmd[j+2]=0;
  U flags=i<2?0x18:i<4?0:0x28;
  H rd=0,wr=0;
  if(i>=6){
   a[9]=CreatePipe(&rd,&wr,&sa,0);if(!a[9]){a[10]=GetLastError();continue;}
   si[15]=0x100;((H*)si)[10]=rd;((H*)si)[11]=wr;((H*)si)[12]=wr;
  }
  a[0]=flags;a[1]=CreateProcessW(path,cmd,0,0,i>=6,flags,0,0,si,&pi);
  if(a[1]){
   a[2]=pi.pid;a[3]=WaitForSingleObject(pi.p,60000);
   a[4]=GetExitCodeProcess(pi.p,a+5);CloseHandle(pi.t);CloseHandle(pi.p);
  }else a[6]=GetLastError();
  if(i>=6){
   CloseHandle(wr);
   if(a[1])a[11]=ReadFile(rd,a+12,5,a+14,0);
   CloseHandle(rd);
  }
 }
 save(DOC L"report.bin",sizeof r);ExitProcess(0);
}
#endif
