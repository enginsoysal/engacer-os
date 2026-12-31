#include "prefix.h"
API U RegOpenKeyExW(H,const W*,U,U,H*);
API U RegCreateKeyTransactedW(H,const W*,U,const W*,U,U,void*,H*,U*,H,void*);
API U RegSetValueExW(H,const W*,U,U,const void*,U);
API U RegQueryValueExW(H,const W*,U*,U*,void*,U*);
API U RegCloseKey(H);
API H CreateTransaction(void*,void*,U,U,U,U,const W*);
API U CommitTransaction(H);
API U RollbackTransaction(H);
static const B seed[128]={
#include "seed.h"
};
static U out[512],n;
#define HK 0x80000001
#define add(v) out[n++]=(U)(v)
static const W*names[]={L"Software\\QaTxA36",L"Software\\QaTxB36",L"Software\\QaTxC36",L"Software\\QaTxD36"};
static void query(H h,U key,U off){
 U type=0,size=128;
 add(RegQueryValueExW(h,L"data",0,&type,out+off,&size));add(type);add(size);
 size=4;add(RegQueryValueExW(h,L"number",0,&type,out+off+32,&size));add(type);add(size);
}
static U exists(U key){
 H h=0;U e=RegOpenKeyExW(HK,names[key],0,1,&h);if(h)RegCloseKey(h);return e;
}
void entry(void){
 InitCommonControls();
 H old=CreateFileW(DOC L"report.bin",0x80000000,0,0,3,0,0);U cold=old!=~(H)0;
 if(cold)CloseHandle(old);
 add(cold);
 if(!cold){
  for(U i=0;i<4;i++)if(exists(i)!=2)ExitProcess(74);
  for(U j=0;j<3;j++){
   H tx=CreateTransaction(0,0,0,0,0,0,0);add(!!tx&&tx!=~(H)0);
   for(U i=j?j+1:0;i<j+2;i++){
    H h=0;U disposition=0;
    add(RegCreateKeyTransactedW(HK,names[i],0,0,0,0xf003f,0,&h,&disposition,tx,0));add(disposition);
    if(!h)ExitProcess(80);
    add(RegSetValueExW(h,L"data",0,3,seed+7*i,128-7*i));
    add(RegSetValueExW(h,L"number",0,4,seed+i*4,4));
    query(h,i,128+i*40);add(exists(i));add(RegCloseKey(h));add(exists(i));
   }
   if(!j)add(CommitTransaction(tx));else if(j==1)add(RollbackTransaction(tx));
   add(CloseHandle(tx));
  }
 }
 for(U i=0;i<2;i++){
  H h=0;add(RegOpenKeyExW(HK,names[i],0,1,&h));if(h){query(h,i,320+i*40);add(RegCloseKey(h));}
 }
 add(exists(2));add(exists(3));
 out[127]=n;
 H t=CreateFileW(cold?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);U count=0;
 if(!WriteFile(t,out,sizeof out,&count,0)||count!=sizeof out||!CloseHandle(t))ExitProcess(82);
 ExitProcess(0);
}
