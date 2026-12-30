#include "prefix.h"
#include "cases.h"
int _fltused=0;
API double ceil(double);API double floor(double);API double ldexp(double,int);API double log10(double);
typedef union { H u;double d; } D;
typedef struct {int kind;const char*name;double x,y,result;} Event;
API void __setusermatherr(int(*)(Event*));
API int *_errno(void);
static H row[554],evt[6];
static int same(const char*a,const char*b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static int handler(Event*e){
 D x,y,z;x.d=e->x;y.d=e->y;z.d=e->result;
 evt[0]++;evt[1]=e->kind;evt[2]=same(e->name,"ldexp")?1:same(e->name,"log10")?2:3;
 evt[3]=x.u;evt[4]=y.u;evt[5]=z.u;
 e->result=123.25+e->kind;return 1;
}
#define RECORD(call) do{*ep=0;z.d=(call);row[n++]=z.u;row[n++]=*ep;}while(0)
void entry(void){
 InitCommonControls();U n=0;int*ep=_errno();D z;
 for(U i=0;i<64;i++){
  D a={inputs[i].d};
  RECORD(ceil(a.d));RECORD(floor(a.d));RECORD(ldexp(a.d,inputs[i].n));RECORD(log10(a.d));
 }
 __setusermatherr(handler);
 for(U i=0;i<5;i++){
  for(U j=0;j<6;j++)evt[j]=0;
  if(i==0)RECORD(ldexp(3.,1300));
  if(i==1)RECORD(ldexp(1.,-1200));
  if(i==2)RECORD(log10(-2.));
  if(i==3)RECORD(log10(-0.));
  if(i==4)RECORD(log10(10.));
  for(U j=0;j<6;j++)row[n++]=evt[j];
 }
 __setusermatherr(0);RECORD(log10(-2.));
 if(n!=554)ExitProcess(74);
 U amt=0;H file=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,row,sizeof row,&amt,0)||amt!=sizeof row||!CloseHandle(file))ExitProcess(83);
 ExitProcess(0);
}
