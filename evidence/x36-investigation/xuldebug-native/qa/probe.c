#include "prefix.h"
API U SetStdHandle(int,H);
API U GetCurrentThreadId(void);
API void OutputDebugStringA(const B*);
API void OutputDebugStringW(const W*);
static const B seed[128]={
#include "seed.h"
};
static U out[512],n;static B a[300];static W wide[300];
#define add(x) do{U val=(U)(x);out[n++]=val;}while(0)
void entry(void){
 InitCommonControls();
 H old=GetStdHandle(-11),h=CreateFileW(DOC L"restart.bin",0x40000000,0,0,1,0,0);U got=0;
 add(GetCurrentProcessId());add(GetCurrentThreadId());
 add(SetStdHandle(-11,h));add(GetStdHandle(-11)==h);add(WriteFile(GetStdHandle(-11),seed,61,&got,0));add(got);
 for(U i=0;i<293;i++){a[i]=33+(seed[i%128]%94);wide[i]=0x400+seed[i%128];}
 a[3]=0xe4;a[127]=13;a[128]=10;wide[63]=0xd83d;wide[64]=0xde37;wide[245]=13;wide[246]=10;
 SetLastError(0xab4321);OutputDebugStringA((const B*)"Check\r\nA");add(GetLastError());
 SetLastError(0xbc4321);OutputDebugStringW(L"Line\n\u03a9");add(GetLastError());
 SetLastError(0xcd4321);OutputDebugStringA(a);add(GetLastError());
 SetLastError(0xde4321);OutputDebugStringW(wide);add(GetLastError());
 add(WriteFile(GetStdHandle(-11),seed+61,67,&got,0));add(got);add(SetStdHandle(-11,old));add(CloseHandle(h));
 out[511]=n;
 H t=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U count=0;
 if(!WriteFile(t,out,sizeof out,&count,0)||count!=sizeof out||!CloseHandle(t))ExitProcess(82);
 ExitProcess(0);
}
