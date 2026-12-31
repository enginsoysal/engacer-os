#include "prefix.h"
API U RegOpenKeyExW(H,const W*,U,U,H*);
API U RegSetKeyValueW(H,const W*,const W*,U,const void*,U);
API U RegRenameKey(H,const W*,const W*);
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
 H twig=0,leaf=0;
 if(!cold){
  add(RegSetKeyValueW(HK,A,0,3,seed+7,51));add(RegSetKeyValueW(HK,B1,L"Data",3,seed+16,64));add(RegSetKeyValueW(HK,C,L"Control",3,seed,128));
  add(RegOpenKeyExW(HK,ROOT,0,1,&ro));add(RegRenameKey(ro,L"Twig",L"Forbidden"));add(RegCloseKey(ro));
  add(RegOpenKeyExW(HK,ROOT,0,0xf003f,&h));add(RegOpenKeyExW(HK,A,0,0xf003f,&twig));add(RegOpenKeyExW(HK,B1,0,1,&leaf));
  add(RegRenameKey(h,L"Twig",L"TwigToo"));add(RegRenameKey(h,L"Twig",L"Turn"));
  absent(A);absent(B1);
  U z=128;add(RegQueryValueExW(twig,0,0,0,out+96,&z));add(z);
  add(RegRenameKey(twig,0,L"Grown"));
  z=128;add(RegQueryValueExW(leaf,L"Data",0,0,out+128,&z));add(z);
  add(RegCloseKey(leaf));add(RegCloseKey(twig));add(RegCloseKey(h));
 }
 absent(A);absent(B1);absent(ROOT L"\\Turn");absent(ROOT L"\\Forbidden");
 query(ROOT L"\\Grown",0,160);
 query(ROOT L"\\Grown\\Stem\\Leaf",L"Data",192);
 query(C,L"Control",224);
 out[95]=n;
 H t=CreateFileW(cold?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);U count=0;
 if(!WriteFile(t,out,sizeof out,&count,0)||count!=sizeof out||!CloseHandle(t))ExitProcess(82);
 ExitProcess(0);
}

