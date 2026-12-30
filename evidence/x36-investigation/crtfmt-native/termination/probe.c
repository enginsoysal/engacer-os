#include "prefix.h"
API int _crt_atexit(void(*)(void));
API void _register_thread_local_exe_atexit_callback(void(*)(void*,U,void*));
API void _c_exit(void);
API void _cexit(void);
API void exit(int);API void _exit(int);
API U GetModuleFileNameW(H,W*,U);
API U SetEnvironmentVariableW(const W*,const W*);
API U GetEnvironmentVariableW(const W*,W*,U);
API U CreateProcessW(const W*,W*,void*,void*,U,U,void*,const W*,void*,void*);
API U WaitForSingleObject(H,U);
API U GetExitCodeProcess(H,U*);
static U r[24],si[26]={104},child;
static struct {H p,t;U pid,tid;} pi;
static W path[512],v[512];
static volatile U events;
static void record(U k){
 events=events*10+k;
 if(child){
  H h=CreateFileW(child==1?DOC L"full.bin":DOC L"fast.bin",0x40000000,0,0,2,0,0);
  U n=0,value=events;
  if(!WriteFile(h,&value,4,&n,0)||n!=4||!CloseHandle(h))ExitProcess(90);
 }
}
static void mark(void){record(2);}
static void blue(void){record(3);}
static void detach(void *x,U y,void*z){record(!x&&!y&&!z?1:9);}
void entry(void){
 InitCommonControls();
 if(GetEnvironmentVariableW(L"EXIT_MODE_36",v,512))child=v[0]-'0';
 _register_thread_local_exe_atexit_callback(detach);
 if(_crt_atexit(mark))ExitProcess(91);
 if(child){
  if(_crt_atexit(blue))ExitProcess(92);
  record(8);
  if(child==1)exit(71);else _exit(73);
  record(6);ExitProcess(94);
 }
 _c_exit();r[0]=events;
 _cexit();r[1]=events;
 _cexit();r[2]=events;
 r[3]=r[1]*100+r[2];
 if(!GetModuleFileNameW(0,path,512))ExitProcess(95);
 for(U i=0;i<2;i++){
  U *a=r+4+i*8;
  a[0]=SetEnvironmentVariableW(L"EXIT_MODE_36",i?L"2":L"1");
  a[1]=CreateProcessW(path,0,0,0,0,0,0,0,si,&pi);
  if(a[1]){
   a[2]=pi.pid;a[3]=WaitForSingleObject(pi.p,60000);
   a[4]=GetExitCodeProcess(pi.p,a+5);CloseHandle(pi.t);CloseHandle(pi.p);
  }else a[6]=GetLastError();
 }
 r[20]=events;
 H f=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U n=0;
 if(!WriteFile(f,r,sizeof r,&n,0)||n!=sizeof r||!CloseHandle(f))ExitProcess(83);
 ExitProcess(0);
}
