#include "prefix.h"
API int _configure_wide_argv(int);
API W*** __p___wargv(void);
API int _initialize_wide_environment(void);
API W** _get_initial_wide_environment(void);
API U _getpid(void);
API void _set_app_type(int);
API U _query_app_type(void);
API U GetModuleFileNameW(H,W*,U);
API U SetEnvironmentVariableW(const W*,const W*);
API U GetEnvironmentVariableW(const W*,W*,U);
API U CreateProcessW(const W*,W*,void*,void*,U,U,void*,const W*,void*,void*);
API U WaitForSingleObject(H,U);
API U GetExitCodeProcess(H,U*);
static U r[32],si[26]={104};
static struct {H p,t;U pid,tid;} pi;
static W path[512],v[512],cmd[768];
#define KEY L"WIDE_36"
#define ONE L"green \u03a9"
#define TWO L"red \u00e9"
static U same(const W*a,const W*b){if(!a||!b)return 0;while(*a&&*b==*a){a++;b++;}return *a==*b;}
static U snapshot(W**p){
 if(!p)return 0;
 for(;*p;p++)if(same(*p,KEY L"=" ONE))return 1;
 return 0;
}
static U add(U i,const W*s){while(*s)cmd[i++]=*s++;return i;}
void entry(void){
 InitCommonControls();
 U child=GetEnvironmentVariableW(KEY,v,512)!=0;
 r[0]=child;r[1]=_getpid();r[2]=GetCurrentProcessId();
 _set_app_type(1);r[3]=_query_app_type();_set_app_type(2);r[4]=_query_app_type();
 r[5]=_configure_wide_argv(1);
 W**a=*__p___wargv();
 U i=0;while(a&&a[i]&&i<12)i++;
 r[6]=i;r[7]=GetModuleFileNameW(0,path,512)&&a&&same(path,*a);
 r[8]=_initialize_wide_environment();
 W**e=_get_initial_wide_environment();
 r[9]=!!e;r[10]=snapshot(e);
 r[11]=SetEnvironmentVariableW(KEY,child?TWO:ONE);
 r[12]=GetEnvironmentVariableW(KEY,v,512)&&same(v,child?TWO:ONE);
 r[13]=snapshot(_get_initial_wide_environment());r[14]=e==_get_initial_wide_environment();
 if(child){
  if(i==5){r[15]=same(a[1],L"QAWIDE");r[16]=same(a[2],L"two \u03a9");r[17]=same(a[3],L"");r[18]=same(a[4],L"fin");}
 }else{
  add(add(add(0,L"\""),path),L"\" QAWIDE \"two \u03a9\" \"\" fin");
  r[15]=CreateProcessW(path,cmd,0,0,0,0,0,0,si,&pi);
  if(r[15]){
   r[16]=pi.pid;r[17]=WaitForSingleObject(pi.p,60000);
   r[18]=GetExitCodeProcess(pi.p,r+19);CloseHandle(pi.t);CloseHandle(pi.p);
   r[20]=GetEnvironmentVariableW(KEY,v,512)&&same(v,ONE);
  }else r[21]=GetLastError();
 }
 U amt=0;H file=CreateFileW(child?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,r,sizeof r,&amt,0)||amt!=sizeof r||!CloseHandle(file))ExitProcess(83);
 ExitProcess(0);
}
