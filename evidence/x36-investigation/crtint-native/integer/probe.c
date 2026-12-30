#include "prefix.h"
#include "cases.h"
API int atoi(const char*);API long strtol(const char*,char**,int);
API H _strtoui64(const char*,char**,int);API int _ltoa_s(long,char*,H,int);API int *_errno(void);
static H row[1136];static B buf[37];
static H off(char*p,const char*x){return !p?(H)-1:p==(char*)123?(H)-2:(H)(p-x);}
void entry(void){
 InitCommonControls();U n=0;int*ep=_errno();
 for(U i=0;i<64;i++){
  const char*x=cases[i].x;int b=cases[i].base;char*end=(char*)123;
  *ep=0;row[n++]=atoi(x);row[n++]=*ep;
  *ep=0;row[n++]=strtol(x,&end,b);row[n++]=off(end,x);row[n++]=*ep;
  end=(char*)123;*ep=0;row[n++]=_strtoui64(x,&end,b);row[n++]=off(end,x);row[n++]=*ep;
 }
 for(U i=0;i<16;i++){
  for(U j=0;j<37;j++)buf[j]=175;
  *ep=0;row[n++]=_ltoa_s(outs[i][0],(char*)buf+1,outs[i][2],outs[i][1]);row[n++]=*ep;
  for(U j=0;j<37;j++)row[n++]=buf[j];
 }
 U amt=0;H file=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,row,sizeof row,&amt,0)||amt!=sizeof row||!CloseHandle(file))ExitProcess(83);
 ExitProcess(0);
}
