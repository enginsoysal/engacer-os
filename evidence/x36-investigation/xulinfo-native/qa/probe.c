#include "prefix.h"
API U GetFileInformationByHandleEx(H,U,void*,U);
API U SetFileInformationByHandle(H,U,void*,U);
API U SetFilePointerEx(H,H,H*,U);
API U GetFileSizeEx(H,H*);
API U FlushFileBuffers(H);
static const B seed[128]={
#include "seed.h"
};
typedef struct {H allocated,eof;U links;B pending,dir;} Std;
_Static_assert(sizeof(Std)==24,"FILE_STANDARD_INFO");
static U out[512],n;static B data[16510];
#define add(v) out[n++]=(U)(v)
#define bad(v) do{SetLastError(0);add(v);add(GetLastError());}while(0)
static void measure(H f){
 Std s;H v=~(H)0;
 add(GetFileInformationByHandleEx(f,1,&s,24));add(s.allocated);add(s.eof);add(s.links);add(s.pending);add(s.dir);
 add(GetFileSizeEx(f,&v));add(v);add(SetFilePointerEx(f,0,&v,1));add(v);
}
void entry(void){
 InitCommonControls();
 H f=CreateFileW(DOC L"restart.bin",0xc0000000,0,0,1,0,0);add(f!=~(H)0);
 for(U i=0;i<12037;i++)data[i]=seed[i%128]^(B)(i+93);
 U amt=0;add(WriteFile(f,data,12037,&amt,0));add(amt);add(FlushFileBuffers(f));add(SetFilePointerEx(f,8081,0,0));
 measure(f);
 U attr[2]={0,0};add(GetFileInformationByHandleEx(f,9,attr,8));add(attr[0]);add(attr[1]);
 U sizes[]={23,7,0,2,4,5,6,7,8,11,256};
 for(U i=0;i<11;i++){
  B*bytes=(B*)(out+128+i*32);U size=sizes[i];
  for(U j=0;j<128;j++)bytes[j]=119;
  U cls=i==0?1:i==1?9:2;
  if(i==10){add(GetFileInformationByHandleEx(f,cls,bytes,128));}
  else bad(GetFileInformationByHandleEx(f,cls,bytes,size));
 }
 H eof=4075;
 bad(SetFileInformationByHandle(f,6,&eof,7));eof=~(H)0;bad(SetFileInformationByHandle(f,6,&eof,8));measure(f);
 eof=4075;add(SetFileInformationByHandle(f,6,&eof,8));measure(f);
 eof=16509;add(SetFileInformationByHandle(f,6,&eof,8));measure(f);
 add(CloseHandle(f));bad(GetFileInformationByHandleEx(f,9,attr,8));bad(SetFileInformationByHandle(f,6,&eof,8));
 f=CreateFileW(DOC L"restart.bin",0x80000000,0,0,3,0,0);add(f!=~(H)0);measure(f);
 eof=23;bad(SetFileInformationByHandle(f,6,&eof,8));
 data[16509]=0xa1;
 add(ReadFile(f,data,16510,&amt,0));add(amt);add(data[16509]);U any=0;
 for(U i=0;i<16509;i++)any|=data[i]^(i<4075?(seed[i%128]^(B)(i+93)):0);
 add(any);add(CloseHandle(f));
 out[127]=n;
 H t=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(t,out,sizeof out,&amt,0)||amt!=sizeof out||!CloseHandle(t))ExitProcess(83);
 ExitProcess(0);
}
