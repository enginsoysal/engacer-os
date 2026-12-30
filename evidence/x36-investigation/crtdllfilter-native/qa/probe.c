#include "prefix.h"
API int _seh_filter_dll(U,void*);API int _seh_filter_exe(U,void*);
API H signal(U,H);
static const B seed[128]={
#include "seed.h"
};
static U row[96],record[64];
static H context[256];static void*pointers[]={record,context};
static volatile U calls,last,fp;
static void handle(U s){calls++;last=s;}
static void floating(U s,U t){calls++;last=s;fp=t;}
static const U sigs[]={11,4,8,8},codes[]={0xc0000005,0xc000001d,0xc000008e,0xc0000090};
void entry(void){
 InitCommonControls();U n=0;
 for(U i=0;i<4;i++){
  U sig=sigs[i],code=codes[i];
  calls=last=fp=0;
  H old=signal(sig,sig==8?(H)floating:(H)handle);if(old==(H)-1)ExitProcess(74);
  for(U j=0;j<3;j++){
   U event=j==0?0x61230000+seed[i]:j==1?0xe06d7363:code;
   record[0]=event;
   row[n++]=_seh_filter_dll(event,pointers);row[n++]=calls;
   if(j<2){row[n++]=_seh_filter_exe(event,pointers);row[n++]=calls;}
  }
  row[n++]=_seh_filter_exe(code,pointers);row[n++]=calls;
  row[n++]=last;row[n++]=fp;
  row[n++]=_seh_filter_exe(code,pointers);row[n++]=calls;
  row[n++]=!signal(sig,1);
  row[n++]=_seh_filter_dll(code,pointers);
  row[n++]=_seh_filter_exe(code,pointers);
  row[n++]=_seh_filter_exe(code,pointers);row[n++]=calls;
  row[n++]=signal(sig,0)==1;
  row[n++]=_seh_filter_dll(code,pointers);row[n++]=_seh_filter_exe(code,pointers);
  signal(sig,old);
 }
 U amt=0;H file=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,row,sizeof row,&amt,0)||amt!=sizeof row||!CloseHandle(file))ExitProcess(83);
 ExitProcess(0);
}
