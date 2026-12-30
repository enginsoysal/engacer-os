#include "prefix.h"
API U RtlGetLastWin32Error(void);
API void RtlSetLastWin32Error(U);
API void* memset(void*,int,H);
API H VirtualQuery(B*,void*,H);
API H GetModuleHandleA(const char*);
API U GetModuleFileNameW(H,W*,U);
API U FreeLibrary(H);
typedef void* (*fillfn)(void*,int,H);
typedef U (*getfn)(void);
typedef void (*setfn)(U);
static U r[4096],kernel;
static B fill[528];
static W path[256];
static const B seed[128]={
#include "seed.h"
};
static U u(const B*p){return *(const U*)p;}
static U h(const B*p){return *(const W*)p;}
static U fnv(const B*p,U len){U x=2166136261;for(U i=0;i<len;i++)x=(x^p[i])*16777619;return x;}
static U matches(const B*p,const char*s){for(;*s;s++,p++)if(*p!=*s)return 0;return !*p;}
static void page(H m,U offset,U*dest){
 struct{H start,alloc;U ap,pad;H size;U state,prot,type,last;} q={0};
 dest[0]=VirtualQuery((B*)m+offset,&q,sizeof q);dest[1]=q.start==m+offset;dest[2]=q.alloc==m;
 dest[3]=q.state;dest[4]=q.prot;dest[5]=q.type;
}
static U item(const B*name){
 if(kernel){
    if(matches(name,"GetLastError"))return 1;
    if(matches(name,"SetLastError"))return 2;
    if(matches(name,"GetCurrentProcessId"))return 3;
    return 0;
 }
 if(matches(name,"RtlGetLastWin32Error"))return 1;
 if(matches(name,"RtlSetLastWin32Error"))return 2;
 if(matches(name,"memset"))return 3;
 return 0;
}
static void checkiat(H m){
 B*exe=(B*)GetModuleHandleA(0);
 if(!exe)return;
 B*entry=exe+u(exe+u(exe+60)+24+120);
 for(;u(entry+12);entry+=20){
  if(!matches(exe+u(entry+12),kernel?"KERNEL32.dll":"ntdll.dll"))continue;
  H*lookup=(H*)(exe+u(entry)),*iat=(H*)(exe+u(entry+16));
  for(U i=0;lookup[i];i++){
   U j=item(exe+lookup[i]+2);
   if(j)r[32+j]=(U)(iat[i]-m);
  }
 }
}
static U capture(const W*path,const void*src,U bytes){
 H f=CreateFileW(path,0x40000000,0,0,1,0,0);U written=0;
 return WriteFile(f,src,bytes,&written,0)&&written==bytes&&CloseHandle(f);
}
static void test(void){
 H m=GetModuleHandleA(kernel?"kernel32.dll":"ntdll.dll");
 r[0]=(U)m;r[1]=(U)(m>>32);if(!m)return;
 H second=LoadLibraryA(kernel?"KERNEL32.DLL":"NTDLL.DLL"),third=LoadLibraryA(kernel?"C:\\Windows\\System32\\kernel32.dll":"C:\\Windows\\System32\\ntdll.dll");
 r[2]=m==second;r[3]=m==third;
 r[4]=GetModuleFileNameW(m,path,256);r[5]=fnv((B*)path,2*(r[4]+1));
 r[6]=!!LoadLibraryA(kernel?"C:\\Users\\Owner\\Documents\\kernel32.dll":"C:\\Users\\Owner\\Documents\\ntdll.dll");r[7]=GetLastError();
 r[8]=!!GetProcAddress(m,"MissingNtQASymbol36");r[9]=GetLastError();
 r[10]=!!GetProcAddress(m,(const char*)65535);r[11]=GetLastError();
 page(m,0,r+12);
 if(r[12]!=48||r[15]!=4096||r[16]!=2||r[17]!=0x1000000)return;
 B*b=(B*)m;
 r[18]=h(b);U pe=u(b+60);if(pe>=3800)return;
 r[19]=u(b+pe);r[20]=h(b+pe+4);r[21]=h(b+pe+6);r[22]=h(b+pe+22)&0x2000;
 B*op=b+pe+24;r[23]=h(op);r[24]=u(op+56);r[25]=u(op+60);
 if(r[25]>4096||r[21]>16)return;
 r[26]=fnv(b,r[25]);r[50]=capture(kernel?DOC L"khead.bin":DOC L"nthead.bin",b,r[25]);
 for(U i=0;i<r[21];i++){
  B*s=op+h(b+pe+20)+40*i;
  U*record=r+64+i*12;
  record[0]=fnv(s,8);record[1]=u(s+8);record[2]=u(s+12);record[3]=u(s+36);
  page(m,record[2],record+4);
  for(U off=4096;off<record[1];off+=4096){
    U q[6];page(m,record[2]+off,q);
    record[10]++;for(U j=0;j<6;j++)if(q[j]!=record[4+j])record[11]++;
  }
  if(matches(s,".text"))r[51]=capture(kernel?DOC L"ktext.bin":DOC L"nttext.bin",b+record[2],record[1]);
 }
 B*dir=b+u(op+112);r[27]=u(dir+16);r[28]=u(dir+20);r[29]=u(dir+24);
 if(r[29]>640)return;
 for(U i=0;i<r[29];i++){
  B*name=b+u(b+u(dir+32)+4*i);
  U len=0;while(len<256&&name[len])len++;
  U*record=r+256+6*i;
  record[0]=fnv(name,len);U ordinal=h(b+u(dir+36)+2*i);
  record[1]=ordinal+r[27];record[2]=u(b+u(dir+28)+4*ordinal);
  record[3]=GetProcAddress(m,(const char*)name)==m+record[2];
  record[4]=GetProcAddress(m,(const char*)(H)record[1])==m+record[2];
  U j=item(name);record[5]=j;
  if(j)r[36+j]=record[2];
 }
 checkiat(m);
 if(kernel){
 H fn1=GetProcAddress(m,"GetLastError"),fn2=GetProcAddress(m,"SetLastError"),fn3=GetProcAddress(m,"GetCurrentProcessId");
 if(!fn1||!fn2||!fn3)return;
 RtlSetLastWin32Error(seed[0]+300);r[40]=((getfn)fn1)();
 ((setfn)fn2)(seed[1]+900);r[41]=RtlGetLastWin32Error();r[42]=GetLastError();
 r[43]=GetCurrentProcessId();r[44]=((getfn)fn3)();
 r[45]=m!=GetModuleHandleA("ntdll.dll");SetLastError(537);r[52]=RtlGetLastWin32Error();
 }else{
 H fn1=GetProcAddress(m,"RtlGetLastWin32Error"),fn2=GetProcAddress(m,"RtlSetLastWin32Error"),fn3=GetProcAddress(m,"memset");
 if(!fn1||!fn2||!fn3)return;
 RtlSetLastWin32Error(seed[0]+300);r[40]=((getfn)fn1)();
 ((setfn)fn2)(seed[1]+900);r[41]=RtlGetLastWin32Error();r[42]=GetLastError();
 r[43]=memset(fill,0x93,528)==fill;
 r[44]=((fillfn)fn3)(fill+4,0,520)==fill+4;
 r[45]=fnv(fill,528);
 }
 r[46]=FreeLibrary(third);r[47]=FreeLibrary(second);r[48]=GetModuleHandleA(kernel?"kernel32.dll":"ntdll.dll")==m;
 RtlSetLastWin32Error(997);r[49]=RtlGetLastWin32Error();
}
void entry(void){
 InitCommonControls();test();
 if(!capture(DOC L"restart.bin",r,sizeof r))ExitProcess(82);
 for(U i=0;i<4096;i++)((volatile U*)r)[i]=0;
 kernel=1;test();
 if(!capture(DOC L"report.bin",r,sizeof r))ExitProcess(83);
 ExitProcess(0);
}

