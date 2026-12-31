#include "prefix.h"
API H GetCurrentProcess(void);
API U K32QueryWorkingSet(H,void*,U);
API U VirtualProtect(void*,H,U,U*);
API void *VirtualAlloc(void*,H,U,U);
API U VirtualFree(void*,H,U);
static const B seed[128]={
#include "seed.h"
};
static U out[512],n;
#define add(x) do{U val=(U)(x);out[n++]=val;}while(0)
#define addr(x) do{H ptr=(H)(x);add(ptr);add(ptr>>32);}while(0)
static H buf[32771],tmp[2];
static void snap(H base,H other){
 H hit[4]={0};U count[4]={0};
 buf[32769]=0x13274586;
 add(K32QueryWorkingSet(GetCurrentProcess(),buf,32769*8));addr(buf[0]);add(buf[32769]);
 for(H i=1;i<=buf[0]&&i<32769;i++){
   H page=buf[i]&~(H)4095;
   for(U j=0;j<4;j++)if(page==(j==3?other:base+4096*j)){count[j]++;hit[j]=buf[i];}
 }
 for(U j=0;j<4;j++){add(count[j]);addr(hit[j]);}
}
void entry(void){
 InitCommonControls();
 volatile B* b=VirtualAlloc(0,12288,0x3000,4);volatile B* c=VirtualAlloc(0,4096,0x3000,4);
 addr(b);addr(c);
 if(!b||!c)ExitProcess(81);
 for(U i=0;i<12288;i++)b[i]=seed[i%128]^i;
 c[14]=seed[33];
 for(U i=0;i<32771;i++)buf[i]=1;
 tmp[1]=0x456789ab;
 SetLastError(0);add(K32QueryWorkingSet(GetCurrentProcess(),tmp,8));add(GetLastError());addr(tmp[0]);add(tmp[1]);
 snap((H)b,(H)c);
 U old=0;add(VirtualProtect((void*)(b+4096),4096,2,&old));add(old);
 snap((H)b,(H)c);
 U bad=0;for(U i=0;i<12288;i++)bad+=(b[i]!=(B)(seed[i%128]^i));add(bad);
 add(VirtualFree((void*)b,0,0x8000));snap((H)b,(H)c);
 add(c[14]);add(VirtualFree((void*)c,0,0x8000));
 SetLastError(0);add(K32QueryWorkingSet(0x1234,buf,32769*8));add(GetLastError());
 out[511]=n;
 H t=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U count=0;
 if(!WriteFile(t,out,sizeof out,&count,0)||count!=sizeof out||!CloseHandle(t))ExitProcess(82);
 ExitProcess(0);
}
