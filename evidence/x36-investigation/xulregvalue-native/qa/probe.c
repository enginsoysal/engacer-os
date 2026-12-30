#include "prefix.h"
API U RegOpenKeyExW(H,const W*,U,U,H*);
API U RegSetKeyValueW(H,const W*,const W*,U,const void*,U);
API U RegDeleteKeyValueW(H,const W*,const W*);
API U RegQueryValueExW(H,const W*,U*,U*,void*,U*);
API U RegCloseKey(H);
static const B seed[128]={
#include "seed.h"
};
static U out[256],n;
#define HK 0x80000001
#define KEY L"Software\\QA36\\Nested"
#define add(v) out[n++]=(U)(v)
static void readback(H key,const W*name,U off){
 U type=0,size=128;
 add(RegQueryValueExW(key,name,0,&type,out+off,&size));add(type);add(size);
}
void entry(void){
 InitCommonControls();
 H old=CreateFileW(DOC L"report.bin",0x80000000,0,0,3,0,0);U cold=old!=~(H)0;
 if(cold)CloseHandle(old);
 add(cold);H h=0,ro=0;
 W text[]=L"Gr\u00fc\u00dfe \u03a9";
 if(!cold){
  add(RegDeleteKeyValueW(HK,KEY,L"never"));
  add(RegSetKeyValueW(HK,KEY,0,1,text,sizeof text));
  add(RegOpenKeyExW(HK,KEY,0,3,&h));add(RegSetKeyValueW(h,0,L"Token",3,seed,23));
  readback(h,L"token",64);
  add(RegSetKeyValueW(HK,KEY,L"Token",3,seed,128));
  add(RegSetKeyValueW(h,0,L"Erasable",3,seed+7,51));readback(h,L"Erasable",96);
  add(RegDeleteKeyValueW(HK,KEY,L"Erasable"));add(RegDeleteKeyValueW(h,0,L"Erasable"));
  add(RegDeleteKeyValueW(h,0,0));add(RegDeleteKeyValueW(HK,KEY,0));
  add(RegSetKeyValueW(h,0,0,1,text,sizeof text));add(RegCloseKey(h));
 }
 add(RegOpenKeyExW(HK,KEY,0,1,&ro));
 add(RegSetKeyValueW(ro,0,L"Token",3,seed+35,47));add(RegDeleteKeyValueW(ro,0,0));
 readback(ro,0,128);readback(ro,L"Token",160);
 U size=128;add(RegQueryValueExW(ro,L"Erasable",0,0,out+192,&size));add(RegCloseKey(ro));
 add(RegOpenKeyExW(HK,KEY,0,1,&ro));readback(ro,L"Token",224);add(RegCloseKey(ro));
 out[63]=n;
 H t=CreateFileW(cold?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);U count=0;
 if(!WriteFile(t,out,sizeof out,&count,0)||count!=sizeof out||!CloseHandle(t))ExitProcess(82);
 ExitProcess(0);
}
