#include "prefix.h"
API U RegOpenKeyExW(H,const W*,U,U,H*);
API U RegSetKeyValueW(H,const W*,const W*,U,const void*,U);
API U RegDeleteTreeW(H,const W*);
API U RegQueryValueExW(H,const W*,U*,U*,void*,U*);
API U RegCloseKey(H);
static const B seed[128]={
#include "seed.h"
};
static U out[256],n;
#define HK 0x80000001
#define ROOT L"Software\\QA36"
#define A ROOT L"\\Twig"
#define B1 A L"\\Stem\\Leaf"
#define C ROOT L"\\TwigToo"
#define D ROOT L"\\EmptyMe"
#define E D L"\\Sub"
#define add(v) out[n++]=(U)(v)
static void query(const W*path,const W*name,U off){
 H h=0;add(RegOpenKeyExW(HK,path,0,1,&h));if(!h)return;
 U type=0,size=128;
 add(RegQueryValueExW(h,name,0,&type,out+off,&size));add(type);add(size);add(RegCloseKey(h));
}
static void absent(const W*path){
 H h=0;add(RegOpenKeyExW(HK,path,0,1,&h));if(h)RegCloseKey(h);
}
void entry(void){
 InitCommonControls();
 H old=CreateFileW(DOC L"report.bin",0x80000000,0,0,3,0,0);U cold=old!=~(H)0;
 if(cold)CloseHandle(old);
 add(cold);H h=0,ro=0;
 W text[]=L"Gr\u00fc\u00dfe \u03a9";
 if(!cold){
  add(RegSetKeyValueW(HK,A,0,3,seed+7,51));add(RegSetKeyValueW(HK,B1,L"Data",3,seed+16,64));
  add(RegSetKeyValueW(HK,C,0,1,text,sizeof text));add(RegSetKeyValueW(HK,C,L"Control",3,seed,128));
  add(RegSetKeyValueW(HK,D,0,3,seed+6,47));add(RegSetKeyValueW(HK,D,L"Other",3,seed+2,61));add(RegSetKeyValueW(HK,E,L"Bytes",3,seed+13,76));
  add(RegOpenKeyExW(HK,ROOT,0,1,&ro));add(RegDeleteTreeW(ro,L"Twig"));add(RegCloseKey(ro));
  query(A,0,96);query(B1,L"Data",128);
  add(RegDeleteTreeW(HK,ROOT L"\\Unknown"));add(RegDeleteTreeW(HK,A));add(RegDeleteTreeW(HK,A));
  add(RegOpenKeyExW(HK,D,0,0x1000b,&h));add(RegDeleteTreeW(h,0));add(RegCloseKey(h));
 }
 absent(A);absent(B1);absent(E);
 add(RegOpenKeyExW(HK,D,0,1,&h));U z=128;
 add(RegQueryValueExW(h,0,0,0,out+160,&z));z=128;add(RegQueryValueExW(h,L"Other",0,0,out+160,&z));add(RegCloseKey(h));
 query(C,0,192);query(C,L"Control",224);
 out[95]=n;
 H t=CreateFileW(cold?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);U count=0;
 if(!WriteFile(t,out,sizeof out,&count,0)||count!=sizeof out||!CloseHandle(t))ExitProcess(82);
 ExitProcess(0);
}

