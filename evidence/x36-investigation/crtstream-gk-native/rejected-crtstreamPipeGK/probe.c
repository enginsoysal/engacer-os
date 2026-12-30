#include "prefix.h"
API int *_errno(void);
API H fopen(const char*,const char*);
API int fclose(H);
API int fgetc(H);
API int ftell(H);
API int feof(H);
API int fseek(H,int,int);
API int __stdio_common_vfscanf(H,H,const char*,void*,void*);
API U _set_abort_behavior(U,U);
API void abort(void);
API U GetModuleFileNameW(H,W*,U);
API U SetEnvironmentVariableW(const W*,const W*);
API U GetEnvironmentVariableW(const W*,W*,U);
API U CreateProcessW(const W*,W*,void*,void*,U,U,void*,const W*,void*,void*);
API U WaitForSingleObject(H,U);
API U GetExitCodeProcess(H,U*);
API U SetStdHandle(int,H);
API U CreatePipe(H*,H*,void*,U);
static struct {U size;void*security;U inherit;} sa={24,0,1};
static U si[26]={104},index;
static struct {H p,t;U pid,tid;} pi;
static W path[512],v[512];
static struct { U flags[8],kids[2][8]; struct {int value,error,pos,eof; B area[64];} rows[44]; } r;
static H file;
#define P(i) (r.rows[index].area+8+24*i)
static void start(const char*mode){file=fopen("C:\\Users\\Owner\\Documents\\restart.bin",mode);if(!file)ExitProcess(74);}
static void finish(void){if(fclose(file))ExitProcess(75);}
static void test(H option,const char *fmt,...){
 __builtin_ms_va_list a;__builtin_ms_va_start(a,fmt);
 for(U i=0;i<64;i++)r.rows[index].area[i]=165;
 *_errno()=0;
 r.rows[index].value=fmt[0]=='@'?(fmt[1]=='g'?fgetc(file):fseek(file,0,0)):__stdio_common_vfscanf(option,file,fmt,0,a);
 r.rows[index].error=*_errno();r.rows[index].pos=ftell(file);r.rows[index].eof=!!feof(file);
 __builtin_ms_va_end(a);index++;
}
#include "cases.h"
void entry(void){
 InitCommonControls();
 U n=0;
 if(GetEnvironmentVariableW(L"ABORT_MODE_36",v,512)){
  U mode=v[0]-'0';
  H h=GetStdHandle(-12);
  if(!WriteFile(h,"test:",5,&n,0)||n!=5)ExitProcess(80);
  if(_set_abort_behavior(mode,0xffffffffU)!=2)ExitProcess(81);
  abort();ExitProcess(82);
 }
 H d=CreateFileW(DOC L"restart.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(d,data,sizeof(data)-1,&n,0)||n!=sizeof(data)-1||!CloseHandle(d))ExitProcess(78);
 run();if(index!=44)ExitProcess(79);
 for(U i=0;i<7;i++)r.flags[i]=_set_abort_behavior(flags[i][0],flags[i][1]);
 if(!GetModuleFileNameW(0,path,512))ExitProcess(95);
 for(U i=0;i<2;i++){
  U *a=r.kids[i];
  a[0]=SetEnvironmentVariableW(L"ABORT_MODE_36",i?L"1":L"0");
  H rd,wr;
  if(!CreatePipe(&rd,&wr,&sa,0))ExitProcess(96);
  si[15]=0x100;((H*)si)[10]=rd;((H*)si)[11]=wr;((H*)si)[12]=wr;
  a[1]=CreateProcessW(path,0,0,0,1,0,0,0,si,&pi);
  if(a[1]){
   a[2]=pi.pid;a[3]=WaitForSingleObject(pi.p,60000);
   a[4]=GetExitCodeProcess(pi.p,a+5);CloseHandle(pi.t);CloseHandle(pi.p);
  }else a[6]=GetLastError();
  CloseHandle(wr);
  char content[512];
  if(a[1]&&!ReadFile(rd,content,512,&n,0))ExitProcess(97);
  CloseHandle(rd);
  H h=CreateFileW(i?DOC L"noisy.bin":DOC L"silent.bin",0x40000000,0,0,1,0,0);
  U z=0;
  if(!WriteFile(h,content,n,&z,0)||z!=n||!CloseHandle(h))ExitProcess(98);
 }
 H f=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,&r,sizeof r,&n,0)||n!=sizeof r||!CloseHandle(f))ExitProcess(83);
 ExitProcess(0);
}
