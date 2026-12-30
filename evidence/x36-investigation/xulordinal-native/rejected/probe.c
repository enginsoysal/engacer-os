#include "prefix.h"
API int CompareStringOrdinal(const W*,int,const W*,int,int);
struct Test{int m,n;W a[9],b[9];};
static const struct Test cases[]={
#include "cases.h"
};
#define N (sizeof cases/sizeof cases[0])
static U results[N][2];
void entry(void){
 InitCommonControls();
 for(U i=0;i<N;i++)for(U j=0;j<2;j++){
  const struct Test*c=&cases[i];
  results[i][j]=(U)CompareStringOrdinal(c->a,c->m,c->b,c->n,(int)j);
 }
 H t=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U count=0;
 if(!WriteFile(t,results,sizeof results,&count,0)||count!=sizeof results||!CloseHandle(t))ExitProcess(82);
 ExitProcess(0);
}

