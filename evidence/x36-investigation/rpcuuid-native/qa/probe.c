#include "prefix.h"
#include "cases.h"
API H GetModuleHandleA(const char*);
API U UuidToStringA(const B*,char**);
API U UuidToStringW(const B*,W**);
API U UuidFromStringA(const char*,B*);
API U UuidFromStringW(const W*,B*);
API U RpcStringFreeA(char**);
API U RpcStringFreeW(W**);
static U u(const B*p){return *(const U*)p;}
static U h(const B*p){return *(const W*)p;}
static U matches(const B*p,const char*s){for(;*s;s++,p++)if(*p!=*s)return 0;return !*p;}
static char *names[]={"UuidToStringA","UuidToStringW","UuidFromStringA","UuidFromStringW","RpcStringFreeA","RpcStringFreeW"};
static U r[4096],ix;
static void checkpe(void){
 B*exe=(B*)GetModuleHandleA(0),*m=(B*)GetModuleHandleA("rpcrt4.dll");
 if(!exe||!m||h(m)!=0x5a4d||u(m+u(m+60))!=0x4550)ExitProcess(74);
 B*entry=exe+u(exe+u(exe+60)+24+120);
 B*exp=m+u(m+u(m+60)+24+112);
 for(U n=0;n<6;n++){
  H iat=0,eat=0,ord=0;
  for(B*e=entry;u(e+12);e+=20){
   if(!matches(exe+u(e+12),"RPCRT4.dll"))continue;
   H*lookup=(H*)(exe+u(e)),*a=(H*)(exe+u(e+16));
   for(U i=0;lookup[i];i++)if(matches(exe+lookup[i]+2,names[n]))iat=a[i];
  }
  for(U i=0;i<u(exp+24);i++){
   if(!matches(m+u(m+u(exp+32)+4*i),names[n]))continue;
   U o=h(m+u(exp+36)+2*i);
   ord=o+u(exp+16);eat=(H)m+u(m+u(exp+28)+4*o);
  }
  r[ix++]=iat!=0;r[ix++]=iat==eat;r[ix++]=iat==GetProcAddress((H)m,names[n]);r[ix++]=iat==GetProcAddress((H)m,(char*)ord);
 }
}
void entry(void){
 InitCommonControls();checkpe();
 for(U i=0;i<10;i++){
  char *a=0;W *b=0;
  r[ix++]=UuidToStringA(ids[i],&a);r[ix++]=UuidToStringW(ids[i],&b);
  r[ix++]=a&&b&&(H)a!=(H)b;
  for(U k=0;k<37;k++){r[ix++]=a?(B)a[k]:255;r[ix++]=b?b[k]:255;}
  r[ix++]=RpcStringFreeA(&a);r[ix++]=RpcStringFreeW(&b);r[ix++]=!a&&!b;
 }
 for(U i=0;i<sizeof(textA)/sizeof(*textA);i++){
   for(U wide=0;wide<2;wide++){
    B b[24];for(U j=0;j<24;j++)b[j]=165;
    U rc=wide?UuidFromStringW(textW[i],b+4):UuidFromStringA(textA[i],b+4);
    r[ix++]=rc;
    for(U j=0;j<24;j++)r[ix++]=rc&&j>=4&&j<20?0:b[j];
   }
 }
 H f=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U n=0;
 if(!WriteFile(f,r,4*ix,&n,0)||n!=ix*4||!CloseHandle(f))ExitProcess(82);
 ExitProcess(0);
}
