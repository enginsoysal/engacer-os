#include "prefix.h"
API int *_errno(void);
API int wcsncpy_s(W*,H,const W*,H);
API char*getenv(const char*);
API U SetEnvironmentVariableW(const W*,const W*);
API U GetEnvironmentVariableW(const W*,W*,U);
static U row[384];
static B seed[128]={
#include "seed.h"
};
static void call(U i,U dst,H cap,const W*src,H n){
 U*r=row+14*i;W b[12];
 for(U j=0;j<12;j++)b[j]=0xa55a;
 int *e=_errno();*e=0;
 r[0]=wcsncpy_s(dst?b+2:0,cap,src,n);r[1]=*e;
 for(U j=0;j<12;j++)r[j+2]=b[j];
}
static int same(const char*s,const char*t){if(!s||!t)return 0;while(*s&&*s==*t){s++;t++;}return *s==*t;}
void entry(void){
 InitCommonControls();
 U*r=row+280;
 W name[]=L"ZQa36_00",value[]=L"v00X",buf[16];char key[]="zqA36_00";
 for(U i=0;i<82;i++){
  name[6]=value[1]='0'+i/10;name[7]=value[2]='0'+i%10;value[3]='A'+seed[i]%26;
  r[0]+=!!SetEnvironmentVariableW(name,value);
 }
 r[1]=!!SetEnvironmentVariableW(L"ZQa36_00X",L"sibling");
 for(U i=0;i<82;i++){
  key[6]='0'+i/10;key[7]='0'+i%10;
  char*v=getenv(key);
  r[2+i]=v&&v[0]=='v'&&v[1]==key[6]&&v[2]==key[7]?v[3]:0;
 }
 r[84]=same(getenv("zqa36_00x"),"sibling");r[85]=!getenv("ZQA36_0");r[86]=!getenv("ZQA36_99");
 r[87]=!getenv("");r[88]=!getenv("ZQA36_00=");
 r[89]=!!SetEnvironmentVariableW(L"ZQa36_00X",L"later");
 r[90]=GetEnvironmentVariableW(L"ZQa36_00X",buf,16)==5&&buf[0]=='l'&&buf[4]=='r';
 r[91]=same(getenv("ZQA36_00X"),"sibling");
 r[92]=!!SetEnvironmentVariableW(name,0);
 r[93]=!GetEnvironmentVariableW(name,buf,16);
 r[94]=!!getenv(key);
 int*ep=_errno();*ep=0;r[95]=!getenv(0);r[96]=*ep;
#include "cases.inc"
 H f=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U n=0;
 if(!WriteFile(f,row,sizeof row,&n,0)||n!=sizeof row||!CloseHandle(f))ExitProcess(83);
 ExitProcess(0);
}
