#include "prefix.h"
API char*getenv(const char*);
API U GetModuleFileNameW(H,W*,U);
API U SetEnvironmentVariableW(const W*,const W*);
API U GetEnvironmentVariableW(const W*,W*,U);
API U CreateProcessW(const W*,W*,void*,void*,U,U,void*,const W*,void*,void*);
API const W*GetCommandLineW(void);
API U WaitForSingleObject(H,U);
API U GetExitCodeProcess(H,U*);
static U r[192],si[26]={104};
static struct {H p,t;U pid,tid;} pi;
static W path[512],v[512],cmd[768];
static B seed[128]={
#include "seed.h"
};
static U add(U i,const W*s){while(*s)cmd[i++]=*s++;return i;}
void entry(void){
 InitCommonControls();
 U child=0;
 for(const W*c=GetCommandLineW();*c;c++)if(*c=='#')child=1;
 r[0]=child;r[1]=GetCurrentProcessId();
 W name[]=L"EnvChild00",value[]=L"v00X";char key[]="eNvChiLd00";
 for(U i=0;i<83;i++){
  name[8]=value[1]=key[8]='0'+i/10;name[9]=value[2]=key[9]='0'+i%10;value[3]='A'+seed[i]%26;
  if(!child)r[2]+=!!SetEnvironmentVariableW(name,value);
  if(GetEnvironmentVariableW(name,v,512)==4&&v[0]=='v'&&v[1]==name[8]&&v[2]==name[9])r[16+i]=v[3];
  if(child){
   char*s=getenv(key);
   if(s&&s[0]=='v'&&s[1]==key[8]&&s[2]==key[9]&&s[3]&&!s[4])r[99+i]=s[3];
  }
 }
 if(child){
  r[3]=!!SetEnvironmentVariableW(name,L"NEW");
  r[4]=GetEnvironmentVariableW(name,v,512)==3&&v[0]=='N'&&v[2]=='W';
  char*s=getenv(key);r[5]=s&&s[3]==value[3];
 }else{
  if(!GetModuleFileNameW(0,path,512))ExitProcess(74);
  add(add(add(0,L"\""),path),L"\" #child");
  r[3]=CreateProcessW(path,cmd,0,0,0,0,0,0,si,&pi);
  if(r[3]){
   r[4]=pi.pid;r[5]=WaitForSingleObject(pi.p,60000);
   r[6]=GetExitCodeProcess(pi.p,r+7);CloseHandle(pi.t);CloseHandle(pi.p);
   r[8]=GetEnvironmentVariableW(name,v,512)==4&&v[3]==value[3];
  }else r[9]=GetLastError();
 }
 U amt=0;H file=CreateFileW(child?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,r,sizeof r,&amt,0)||amt!=sizeof r||!CloseHandle(file))ExitProcess(83);
 ExitProcess(0);
}
