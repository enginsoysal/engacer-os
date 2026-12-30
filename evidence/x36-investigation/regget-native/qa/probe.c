#include "prefix.h"
API U RegCreateKeyExW(H,const W*,U,void*,U,U,void*,H*,void*);
API U RegSetValueExW(H,const W*,U,U,const void*,U);
API U RegCloseKey(H);
API U RegGetValueW(H,const W*,const W*,U,U*,void*,U*);
API U SetEnvironmentVariableW(const W*,const W*);
static const B seed[128]={
#include "seed.h"
};
static const struct {U mode; const W *name;U flag;int cap;} cases[]={
#include "cases.h"
};
static struct {U status,type,len;B data[56];} r[sizeof cases/sizeof cases[0]];
void entry(void){
 InitCommonControls();
 H h=0,k=0;U d=0;
 if(!SetEnvironmentVariableW(L"QA_VAL_36",L"Y7"))ExitProcess(71);
 if(RegCreateKeyExW(0x80000001,L"Software\\QA36",0,0,0,0x2001f,0,&h,&d))ExitProcess(72);
 if(RegCreateKeyExW(h,L"Nest",0,0,0,3,0,&k,&d))ExitProcess(73);
 if(RegSetValueExW(h,L"Text",0,1,L"\x00c1V36",10)||RegSetValueExW(h,L"N",0,4,seed,4)||RegSetValueExW(h,L"Bin",0,3,seed+4,7)||RegSetValueExW(h,L"Big",0,11,seed+12,8)||RegSetValueExW(h,L"Env",0,2,L"%QA_VAL_36%\\tail",sizeof L"%QA_VAL_36%\\tail")||RegSetValueExW(k,0,0,1,L"Child",12))ExitProcess(74);
 for(U i=0;i<sizeof cases/sizeof cases[0];i++){
  for(U j=0;j<56;j++)r[i].data[j]=0xac;
  r[i].type=0xdead;r[i].len=cases[i].cap<0?0:cases[i].cap;
  r[i].status=RegGetValueW(cases[i].mode==2?k:h,cases[i].mode==1?L"Nest":0,cases[i].name,cases[i].flag,&r[i].type,cases[i].cap<0?0:r[i].data+4,&r[i].len);
 }
 if(RegCloseKey(k)||RegCloseKey(h))ExitProcess(75);
 H f=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U written=0;
 if(!WriteFile(f,r,sizeof r,&written,0)||written!=sizeof r||!CloseHandle(f))ExitProcess(82);
 ExitProcess(0);
}
