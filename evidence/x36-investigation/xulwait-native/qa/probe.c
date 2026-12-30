#include "prefix.h"
API H CreateThread(void*,H,U(*)(void*),void*,U,U*);
API U WaitForSingleObject(H,U);
API U GetTickCount(void);
API U WaitOnAddress(volatile void*,void*,H,U);
API void WakeByAddressSingle(void*);
API void WakeByAddressAll(void*);
static U out[128],n;
static H values[2]={0x43987624432107abULL,0x43987624432107abULL};
static volatile U ready[4],done[4];
static U seen[4],ok[4];
#define add(v) out[n++]=(U)(v)
static U worker(void*p){
 U i=(U)(H)p;H*a=&values[i==3],v=*a;
 ready[i]=1;ok[i]=WaitOnAddress(a,&v,8,30000);seen[i]=*(volatile U*)a;done[i]=1;return 0;
}
static U votes(void){return done[0]+done[1]+done[2];}
void entry(void){
 InitCommonControls();
 H threads[4];H word=values[0],x;
 for(U size=1;size<=8;size*=2){
 x=word^((H)0x80<<(8*(size-1)));add(WaitOnAddress(&word,&x,size,0));
 x=size==8?word:word^((H)1<<(8*size));add(WaitOnAddress(&word,&x,size,0));add(GetLastError());
 }
 x=word;
 add(WaitOnAddress(&word,&x,3,1));add(GetLastError());
 add(WaitOnAddress(0,&x,4,0));add(GetLastError());
 add(WaitOnAddress(&word,0,4,0));add(GetLastError());
 WakeByAddressSingle(&word);WakeByAddressAll(&word);
 U start=GetTickCount();add(WaitOnAddress(&word,&x,8,120));add(GetLastError());add(GetTickCount()-start);
 for(U i=0;i<4;i++){threads[i]=CreateThread(0,0,worker,(void*)(H)i,0,0);add(!!threads[i]);for(U j=0;j<600&&!ready[i];j++)Sleep(5);add(ready[i]);Sleep(100);}
 add(votes());add(done[3]);
 WakeByAddressSingle(values);
 for(U j=0;j<600&&!votes();j++)Sleep(5);
 Sleep(105);add(votes());add(done[3]);
 values[0]=23;WakeByAddressAll(values);
 for(U j=0;j<600&&votes()<3;j++)Sleep(5);
 add(votes());add(done[3]);
 values[1]=27;WakeByAddressSingle(values+1);
 for(U i=0;i<4;i++){add(WaitForSingleObject(threads[i],5000));add(ok[i]);add(CloseHandle(threads[i]));add(seen[i]);}
 add(done[3]);out[127]=n;
 H t=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U count=0;
 if(!WriteFile(t,out,sizeof out,&count,0)||count!=sizeof out||!CloseHandle(t))ExitProcess(82);
 ExitProcess(0);
}
