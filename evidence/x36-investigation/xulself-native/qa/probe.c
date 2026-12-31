#include "prefix.h"
API H GetCurrentProcess(void);
API H OpenProcess(U,U,U);
API H VirtualQueryEx(H,const void*,void*,H);
API U VirtualProtectEx(H,void*,H,U,U*);
API void *VirtualAlloc(void*,H,U,U);
API U VirtualFree(void*,H,U);
static const B seed[128]={
#include "seed.h"
};
static U out[512],n;
#define add(x) do{U val=(U)(x);out[n++]=val;}while(0)
static void query(H h,void*p,U j){
 U*buf=out+64+16*j;buf[12]=0x1234;add(VirtualQueryEx(h,p,buf,48));
}
void entry(void){
 InitCommonControls();
 H self=GetCurrentProcess(),real=OpenProcess(0x408,0,GetCurrentProcessId()),ro=OpenProcess(0x400,0,GetCurrentProcessId());
 add(!!real&&!!ro&&real!=self&&ro!=self&&real!=ro);
 B*b=VirtualAlloc(0,12288,0x3000,4);if(!b)ExitProcess(81);
 add((H)b);add((H)b>>32);
 for(U i=0;i<12288;i++)((volatile B*)b)[i]=seed[i%128]^i;
 query(self,b,0);query(real,b+5011,1);
 U old=0;add(VirtualProtectEx(real,b+4096,4096,2,&old));add(old);
 query(real,b+4095,2);query(ro,b+4096,3);query(self,b+8192,4);
 add(VirtualProtectEx(ro,b+4096,4096,4,&old));add(GetLastError());query(real,b+8191,5);
 add(VirtualProtectEx(self,b+4096,4096,4,&old));add(old);
 query(real,b,6);query(ro,b+12287,7);
 U bad=0;for(U i=0;i<12288;i++)bad+=((volatile B*)b)[i]!=(B)(seed[i%128]^i);
 add(bad);((volatile B*)b)[4756]=seed[40];add(((volatile B*)b)[4756]);
 add(VirtualFree(b,0,0x8000));add(CloseHandle(real));add(CloseHandle(ro));out[511]=n;
 H t=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U count=0;
 if(!WriteFile(t,out,sizeof out,&count,0)||count!=sizeof out||!CloseHandle(t))ExitProcess(82);
 ExitProcess(0);
}
