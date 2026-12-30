#include "prefix.h"
API U RegSetKeyValueW(H,const W*,const W*,U,const void*,U);
API U RegDeleteKeyValueW(H,const W*,const W*);
API U GetUserGeoID(U);
API U GetGeoInfoW(U,U,W*,U,W);
#define K 0x80000001,L"Control Panel\\International\\Geo",L"Nation"
static U out[512],n;static W names[54][24];static const U ids[]={21,39,84,94,122,176,235,242,244},fields[]={4,5,8,12,14,15};
#define add(x) do{U val=(U)(x);out[n++]=val;}while(0)
#define set(v) add(RegSetKeyValueW(K,1,v,sizeof(v)));add(GetUserGeoID(16))
void entry(void){
 InitCommonControls();
 add(GetUserGeoID(16));set(L"176");add(GetUserGeoID(14));set(L"244");set(L"176x");add(RegDeleteKeyValueW(K));add(GetUserGeoID(16));
 W b[32];add(GetGeoInfoW(999999,4,b,32,1033));add(GetLastError());add(GetGeoInfoW(176,666,b,32,1033));add(GetLastError());
 for(U i=0;i<54;i++){
  U g=ids[i/6],x=fields[i%6],len=GetGeoInfoW(g,x,0,0,1033);add(len);
  if(!len||len>=24)continue;
  b[len-1]=0x1234;add(GetGeoInfoW(g,x,b,len-1,1033));add(GetLastError());add(b[len-1]==0x1234);
  for(U j=0;j<24;j++)names[i][j]=0xcccc;
  add(GetGeoInfoW(g,x,names[i],len,1033));
 }
 H f=CreateFileW(DOC L"restart.bin",0x40000000,0,0,1,0,0);U got=0;
 add(WriteFile(f,names,sizeof names,&got,0));add(got);add(CloseHandle(f));
 out[511]=n;
 H t=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U count=0;
 if(!WriteFile(t,out,sizeof out,&count,0)||count!=sizeof out||!CloseHandle(t))ExitProcess(82);
 ExitProcess(0);
}
