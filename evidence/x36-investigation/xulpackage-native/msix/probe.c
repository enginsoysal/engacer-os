#include "prefix.h"
API U GetCurrentPackageFullName(U*,W*);
API U GetCurrentApplicationUserModelId(U*,W*);
static U out[512],n;
#define add(x) do{U val=(U)(x);out[n++]=val;}while(0)
typedef U(*Query)(U*,W*);
static void check(Query f){
 U length=0;
 add(f(&length,0));add(length);
 W text[144];for(U i=0;i<144;i++)text[i]=0xcccc;
 U small=2;add(f(&small,text));add(small);add(text[2]);
 U cap=length&&length<144?length:143;
 add(f(&cap,text));add(cap);
 for(U i=0;i<144;i++)add(text[i]);
}
void entry(void){
 InitCommonControls();check(GetCurrentPackageFullName);check(GetCurrentApplicationUserModelId);
 out[511]=n;
 H t=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U count=0;
 if(!WriteFile(t,out,sizeof out,&count,0)||count!=sizeof out||!CloseHandle(t))ExitProcess(82);
 ExitProcess(0);
}
