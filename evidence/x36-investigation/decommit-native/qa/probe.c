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
API B *VirtualAlloc(B*,H,U,U);
API U VirtualFree(B*,H,U);
static const B seed[128]={
#include "seed.h"
};
#define PAGE 4096u
#define LEN (21*PAGE)
static U hash(volatile B*p,U len){U x=2166136261u;for(U i=0;i<len;i++)x=(x^p[i])*16777619u;return x;}
#ifdef _WIN64
API H VirtualQuery(B*,void*,H);
API void QueryInterruptTime(H*);
API U GetTickCount(void);
static void snapshot(B*p,U k,U offset){
 struct {H base,alloc;U ap,pad;H len;U state,prot,type,last;} q={0};
 r[k]=VirtualQuery(p+offset,&q,sizeof q);
 r[k+1]=q.base-(H)p;r[k+2]=q.alloc==(H)p;r[k+3]=q.len;r[k+4]=q.state;r[k+5]=q.prot;r[k+6]=q.type;
}
#else
#define snapshot(a,b,c)
#endif
void entry(void){
 r[0]=sizeof(H);r[1]=GetCurrentProcessId();
 B*p=VirtualAlloc(0,LEN,0x3000,4);if(!p)ExitProcess(74);
 r[2]=(H)p;
 for(U i=0;i<LEN;i++)p[i]=seed[i%128]^(i/PAGE);
 for(U i=0;i<21;i++)r[3+i]=hash(p+i*PAGE,PAGE);
 snapshot(p,70,0);
 r[24]=VirtualFree(p+18*PAGE-1,2,0x4000);
 r[25]=VirtualFree(p+17*PAGE+7,2,0x4000);
 snapshot(p,77,17*PAGE);snapshot(p,84,19*PAGE);
 r[26]=hash(p+16*PAGE,PAGE);r[27]=hash(p+19*PAGE,PAGE);
 B*q=VirtualAlloc(p+18*PAGE-1,2,0x1000,4);r[28]=q==p+17*PAGE;
 if(q==p+17*PAGE){
  for(U i=0;i<21;i++)r[29+i]=hash(p+i*PAGE,PAGE);
  for(U i=0;i<8192;i++){if(((volatile B*)q)[i])r[50]++;q[i]=seed[i%128]^0xaa;}
  r[51]=hash(q,8192);
  r[52]=VirtualAlloc(q,8192,0x1000,4)==q;r[53]=hash(q,8192);
  snapshot(p,91,17*PAGE);
 }
 r[54]=VirtualFree(p+LEN-1,2,0x4000);r[55]=GetLastError();
 r[56]=hash(p+20*PAGE,PAGE);
 r[57]=VirtualFree(p+PAGE,0,0x4000);r[58]=GetLastError();
 r[59]=VirtualFree(p,1,0x8000);r[60]=GetLastError();
 r[61]=VirtualFree(p,0,0x4000);snapshot(p,98,0);
 B*b=VirtualAlloc(p,LEN,0x1000,4);r[62]=b==p;
 if(b==p)r[63]=hash(p,LEN);
 r[64]=VirtualFree(p,0,0x8000);
 r[65]=VirtualFree(p,1,0x4000);r[66]=GetLastError();
#ifdef _WIN64
 H t=0,u=0;U m=GetTickCount();QueryInterruptTime(&t);Sleep(150);QueryInterruptTime(&u);
 r[106]=GetTickCount()-m;r[107]=u-t;r[108]=t!=0&&u>t&&u-t<0xffffffffu;
#endif
 save(sizeof(H)==8?DOC L"d1.bin":DOC L"d2.bin",sizeof r);ExitProcess(sizeof(H)*5);
}

#else
static U si[26]={104};
static struct {H p,t;U pid,tid;} pi;
static W path[512],cmd[768];
void entry(void){
 InitCommonControls();
 U at=GetModuleFileNameW(0,path,512);while(at&&path[at-1]!='\\')at--;
 if(!at||at>450)ExitProcess(82);
 for(U i=0;i<2;i++){
  U *a=r+i*16;const W *s=i%2?L"c32.exe":L"c64.exe";U j=at;
  while(*s)path[j++]=*s++;
  path[j]=0;cmd[0]='"';for(U k=0;k<j;k++)cmd[k+1]=path[k];cmd[j+1]='"';cmd[j+2]=0;
  a[1]=CreateProcessW(path,cmd,0,0,0,0,0,0,si,&pi);
  if(a[1]){
   a[2]=pi.pid;a[3]=WaitForSingleObject(pi.p,60000);
   a[4]=GetExitCodeProcess(pi.p,a+5);CloseHandle(pi.t);CloseHandle(pi.p);
  }else a[6]=GetLastError();

 }
 save(DOC L"report.bin",sizeof r);ExitProcess(0);
}
#endif
