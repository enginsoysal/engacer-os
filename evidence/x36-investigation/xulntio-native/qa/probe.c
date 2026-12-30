#include "prefix.h"
typedef long long L;
typedef struct {H status,n;} IOSB;
API H CreateEventW(void*,U,U,const W*);
API U WaitForSingleObject(H,U);
API H ReOpenFile(H,U,U,U);
API U SetFilePointerEx(H,L,L*,U);
API U NtWriteFile(H,H,H,H,IOSB*,B*,U,L*,U*);
API U NtReadFile(H,H,H,H,IOSB*,B*,U,L*,U*);
static B seed[128]={
#include "seed.h"
};
#define N 12557
static U out[512],n;static B contents[N],full[N+128];static H ev;
#define add(x) do{U val=(U)(x);out[n++]=val;}while(0)
static void pos(H h){L p=-1;add(SetFilePointerEx(h,0,&p,1));add(p);}
static void io(U write,H file,B*buf,U bytes,L*offset){
 IOSB b={12,34};SetLastError(4242);
 U err=write?NtWriteFile(file,ev,0,0,&b,buf,bytes,offset,0):NtReadFile(file,ev,0,0,&b,buf,bytes,offset,0);
 add(err);add(b.status);add(b.n);add(GetLastError());add(WaitForSingleObject(ev,0));add(WaitForSingleObject(ev,0));
}
void entry(void){
 InitCommonControls();
 for(U i=0;i<N;i++)contents[i]=seed[i%128]^(B)(i/113);
 ev=CreateEventW(0,0,0,0);add(ev!=0);
 H f=CreateFileW(DOC L"restart.bin",0xc0000000,3,0,1,0,0);add(f!=~(H)0);
 io(1,f,contents,N,0);pos(f);
 H bad=ReOpenFile(f,0x80000000,0,0);add(bad==~(H)0);add(GetLastError());
 H r=ReOpenFile(f,0x80000000,3,0);H w=ReOpenFile(f,0x40000000,3,0);
 add(r!=~(H)0&&w!=~(H)0&&f!=w&&r!=f&&r!=w);pos(r);pos(w);
 L off=4093;io(0,r,(B*)(out+192),71,&off);pos(r);pos(f);
 io(0,r,(B*)(out+224),49,0);pos(r);
 io(0,w,(B*)(out+270),38,0);io(1,r,seed,23,0);
 off=8188;io(1,w,seed,128,&off);pos(w);pos(r);pos(f);
 off=-1;io(1,w,seed+12,51,&off);pos(w);
 off=0;io(0,r,full,sizeof full,&off);pos(r);pos(f);
 U diff=0;for(U i=0;i<N+51;i++){
 B expected=i>=N?seed[i-N+12]:(i>=8188&&i<8316?seed[i-8188]:contents[i]);
 if(full[i]!=expected)diff++;}
 add(diff);io(0,r,(B*)(out+250),5,0);
 add(CloseHandle(w));add(CloseHandle(r));add(CloseHandle(f));
 io(0,r,(B*)(out+250),5,0);bad=ReOpenFile(f,0x80000000,3,0);add(bad==~(H)0);add(GetLastError());
 add(CloseHandle(ev));out[511]=n;
 H t=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U count=0;
 if(!WriteFile(t,out,sizeof out,&count,0)||count!=sizeof out||!CloseHandle(t))ExitProcess(82);
 ExitProcess(0);
}
