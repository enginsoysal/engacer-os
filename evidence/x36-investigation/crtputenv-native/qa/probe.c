#include "prefix.h"
API int *_errno(void);
API U SetEnvironmentVariableW(const W*,const W*);
API U GetEnvironmentVariableW(const W*,W*,U);
API U GetEnvironmentVariableA(const char*,char*,U);
API int _putenv(const char*);
API char*getenv(const char*);API W*_wgetenv(const W*);
API int _initialize_wide_environment(void);API int _initialize_narrow_environment(void);
API char**_get_initial_narrow_environment(void);API W**_get_initial_wide_environment(void);
static U row[128];static B seed[128]={
#include "seed.h"
};
static U eq(const char*s,const char*t){if(!s||!t)return s==t;while(*s&&*s==*t){s++;t++;}return *s==*t;}
static U weq(const W*s,const W*t){if(!s||!t)return s==t;while(*s&&*s==*t){s++;t++;}return *s==*t;}
static char**start;static W**wide;
static U snapshot(void){
 U mask=0;
 if(start&&start==_get_initial_narrow_environment())for(char**p=start;*p;p++)if(eq(*p,"QA36=begin"))mask|=1;
 if(wide&&wide==_get_initial_wide_environment())for(W**p=wide;*p;p++)if(weq(*p,L"QA36=begin"))mask|=2;
 return mask;
}
static U readback(const char*n,const W*t){
 W w[96];char a[96];U mask=0;
 if(eq(getenv("qA36"),n))mask|=1;
 if(weq(_wgetenv(L"Qa36"),t))mask|=2;
 U k=GetEnvironmentVariableW(L"qa36",w,96);
 if(t?(k&&weq(w,t)):(!k&&GetLastError()==203))mask|=4;
 k=GetEnvironmentVariableA("QA36",a,96);
 if(n?(k&&eq(a,n)):(!k&&GetLastError()==203))mask|=8;
 return mask;
}
void entry(void){
 InitCommonControls();U*r=row;
 r[0]=!!SetEnvironmentVariableW(L"QA36",L"begin");
 r[1]=_initialize_narrow_environment();r[2]=_initialize_wide_environment();
 start=_get_initial_narrow_environment();wide=_get_initial_wide_environment();r[3]=snapshot();
 r[4]=readback("begin",L"begin");
 r[5]=_putenv("qa36=one=two");r[6]=readback("one=two",L"one=two");r[7]=snapshot();
 r[8]=_putenv("QA36=");r[9]=readback(0,0);
 r[10]=_putenv("Qa36=more \xce\xa9");r[11]=readback("more \xce\xa9",L"more \u03a9");
 int*ep=_errno();const char*bad[]={0,"=no","noequals",""};
 for(U i=0;i<4;i++){*ep=0;r[12+2*i]=_putenv(bad[i]);r[13+2*i]=*ep;}
 *ep=0;r[20]=!_wgetenv(0);r[21]=*ep;
 r[22]=readback("more \xce\xa9",L"more \u03a9");r[23]=snapshot();
 r[24]=_putenv("QA36X=control");
 for(U i=0;i<80;i++){
  char input[]="qA36=A",expect[]="A";W wx[]=L"A";
  input[5]=expect[0]='A'+seed[i]%26;wx[0]=expect[0];
  if(_putenv(input))continue;
  input[5]=0;r[32+i]=readback(expect,wx)==15?wx[0]:0;
 }
 r[25]=_putenv("qa36=");r[26]=readback(0,0);r[27]=snapshot();
 r[28]=eq(getenv("qa36x"),"control");r[29]=weq(_wgetenv(L"QA36X"),L"control");
 H f=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U n=0;
 if(!WriteFile(f,row,sizeof row,&n,0)||n!=sizeof row||!CloseHandle(f))ExitProcess(83);
 ExitProcess(0);
}
