#include "prefix.h"
API U GetTickCount(void);
API U GetCommState(H,void*);
API U SetCommState(H,void*);
API U GetCommTimeouts(H,void*);
API U SetCommTimeouts(H,void*);
struct DCB{U bytes,rate,flags;W reserved,xon,xoff;B bits,parity,stop,chars[5];W pad;};
_Static_assert(sizeof(struct DCB)==28,"DCB");
static const B seed[128]={
#include "seed.h"
};
static U out[512],n;
#define add(x) do{U val=(U)(x);out[n++]=val;}while(0)
void entry(void){
 InitCommonControls();
 H h=CreateFileW(L"\\\\.\\COM2",0xc0000000,0,0,3,0,0);
 add(h!=~(H)0);H again=CreateFileW(L"COM2",0xc0000000,0,0,3,0,0);add(again==~(H)0);add(GetLastError());
 struct DCB got={.bytes=28},d={.bytes=28,.rate=9600,.flags=1,.bits=8};
 add(GetCommState(h,&got));add(got.bytes);
 add(SetCommState(h,&d));d.rate=123457;add(SetCommState(h,&d));add(GetLastError());
 add(GetCommState(h,&got));add(got.bytes);add(got.rate);add(got.flags);add(got.bits);add(got.parity);add(got.stop);
 U t[5]={0,0,5000,0,5000},v[5]={0};add(SetCommTimeouts(h,t));add(GetCommTimeouts(h,v));for(U i=0;i<5;i++)add(v[i]);
 U bytes=0;add(WriteFile(h,seed,12,&bytes,0));add(bytes);bytes=0;add(ReadFile(h,out+64,12,&bytes,0));add(bytes);
 t[2]=130;add(SetCommTimeouts(h,t));bytes=98;U before=GetTickCount();add(ReadFile(h,out+68,1,&bytes,0));add(bytes);add(GetTickCount()-before);
 add(CloseHandle(h));add(GetCommState(h,&got));add(GetLastError());
 out[511]=n;
 H f=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U count=0;
 if(!WriteFile(f,out,sizeof out,&count,0)||count!=sizeof out||!CloseHandle(f))ExitProcess(82);
 ExitProcess(0);
}
