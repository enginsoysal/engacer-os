#include "prefix.h"
typedef U (*Callback)(H,H,H,H,U,U,H,H,void*);
API U CopyFileExW(const W*,const W*,Callback,void*,U*,U);
API U GetFileSizeEx(H,H*);
API U GetFileAttributesW(const W*);
static const B seed[128]={
#include "seed.h"
};
#define SIZE 153827
#define SRC DOC L"source.bin"
static U out[512],cancel,token,idx,n;static B data[SIZE];
#define add(v) out[n++]=(U)(v)
static U step(H length,H done,H stream,H sent,U number,U reason,H source,H dest,void *arg){
 U *slot=out+64+idx*64;
 U count=slot[0]++;
 if(count>=5)return 1;
 slot+=1+count*12;
 H a=0,b=0;
 slot[0]=length;slot[1]=done;slot[2]=stream;slot[3]=sent;slot[4]=number;slot[5]=reason;
 slot[6]=arg==&token&&token==idx+1234;slot[7]=!!source&&!!dest&&source!=dest;
 slot[8]=GetFileSizeEx(source,&a);slot[9]=a;slot[10]=GetFileSizeEx(dest,&b);slot[11]=b;
 if(!done)return 0;
 if(idx==4)cancel=1;
 return idx>=1&&idx<=3?idx:0;
}
static U create(const W *path,U len){
 H file=CreateFileW(path,0x40000000,0,0,1,0,0);
 U count=0;if(!WriteFile(file,data,len,&count,0)||count!=len)return 0;
 return CloseHandle(file);
}
void entry(void){
 InitCommonControls();
 for(U i=0;i<SIZE;i++)data[i]=seed[(i*3+13)&127]^((B)(i+29+(i>>10)));
 add(create(SRC,SIZE));add(create(DOC L"guard.bin",173));
 const W*names[]={DOC L"full.bin",DOC L"cancel.bin",DOC L"stop.bin",DOC L"quiet.bin",DOC L"flag.bin",DOC L"notstart.bin",DOC L"guard.bin"};
 for(idx=0;idx<7;idx++){
  token=idx+1234;cancel=idx==5;
  U ok=CopyFileExW(SRC,names[idx],step,&token,&cancel,idx==6);
  add(ok);add(ok?0:GetLastError());add(cancel);
  U attr=GetFileAttributesW(names[idx]);add(attr!=~0U);
 }
 out[63]=n;
 H t=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U count=0;
 if(!WriteFile(t,out,sizeof out,&count,0)||count!=sizeof out||!CloseHandle(t))ExitProcess(82);
 ExitProcess(0);
}
