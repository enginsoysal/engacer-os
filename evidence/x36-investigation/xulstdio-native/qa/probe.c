#include "prefix.h"
API int *_errno(void);
API H fopen(const char*,const char*);
API int fclose(H);API int fflush(H);
API int ferror(H);API int feof(H);API int fgetc(H);API int fputc(int,H);
API int ftell(H);API int _fileno(H);
API void rewind(H);API int _isatty(int);API int putchar(int);API int puts(const char*);
API int _mktemp_s(char*,H);API int _wmktemp_s(W*,H);
API U GetModuleFileNameW(H,W*,U);
API U SetEnvironmentVariableW(const W*,const W*);
API U GetEnvironmentVariableW(const W*,W*,U);
API U CreateProcessW(const W*,W*,void*,void*,U,U,void*,const W*,void*,void*);
API U WaitForSingleObject(H,U);
API U GetExitCodeProcess(H,U*);
API U CreatePipe(H*,H*,void*,U);
API U GetFileAttributesW(const W*);
static struct {U size;void*security;U inherit;} sa={24,0,1};
static U si[26]={104},n;
static struct {H p,t;U pid,tid;} pi;
static W path[512],v[512];
static int r[512],*ep;
static B seed[128]={
#include "seed.h"
};
static void add(int v){r[n++]=v;}
static void persist(const W*p,const void*d,U size){
 U written=0;H f=CreateFileW(p,0x40000000,0,0,1,0,0);
 if(!WriteFile(f,d,size,&written,0)||written!=size||!CloseHandle(f))ExitProcess(82);
}
#define DOC8 "C:\\Users\\Owner\\Documents\\"
static void temp(int wide){
 W x[96]=DOC L"wideXXXXXX",a[96]={0},b[96]={0};
 char y[96]=DOC8 "byteXXXXXX";
 U len=0;while(y[len])len++;
 for(U i=0;i<2;i++){
  W *dest=i?b:a;
  for(U k=len-6;k<len;k++)x[k]=y[k]='X';
  add(wide?_wmktemp_s(x,96):_mktemp_s(y,96));
  for(U k=0;k<95;k++)dest[k]=wide?x[k]:(B)y[k];
  U valid=1;for(U k=0;k<len;k++)if(!dest[k])valid=0;
  if(!i)add(valid&&dest[len]==0);
  else {U diff=0;for(U k=0;k<len;k++)diff|=a[k]!=b[k];add(diff&&valid&&dest[len]==0);}
  add(GetFileAttributesW(dest)==0xffffffffU);
  if(!i){
    for(U k=0;k<len-6;k++)if(dest[k]!=(wide?(DOC L"wide")[k]:(DOC8 "byte")[k]))ExitProcess(78);
    persist(dest,seed,sizeof seed);
  }
 }
 for(U i=0;i<3;i++){
   const char*q=i==0?"X":i==1?"WrongXXXX":"smallXXXXXX";
   U k=0;do{x[k]=y[k]=q[k];}while(q[k++]);
   *ep=0;add(wide?_wmktemp_s(x,i==2?5:96):_mktemp_s(y,i==2?5:96));add(*ep);add(!(wide?x[0]:y[0]));
 }
 for(U k=0;k<len;k++){r[128+wide*128+k]=a[k];r[192+wide*128+k]=b[k];}
}
void entry(void){
 InitCommonControls();ep=_errno();
 if(GetEnvironmentVariableW(L"PIPE36",v,512)){
   int terminal=_isatty(1),a=putchar('~'),b=puts("XUL-pipe");
   ExitProcess(terminal?31:a!='~'?32:b<0?33:47);
 }
 const char*file=DOC8 "challenge.bin";H f=fopen(file,"rb");if(!f)ExitProcess(70);
 int fd=_fileno(f);
 add(_isatty(fd));add(!!ferror(f));add(!!feof(f));add(fgetc(f));add(ftell(f));
 for(U i=1;i<128;i++)fgetc(f);
 add(ftell(f));add(!!feof(f));add(fgetc(f));add(!!feof(f));add(!!ferror(f));
 rewind(f);add(ftell(f));add(!!feof(f));add(!!ferror(f));add(fgetc(f));fclose(f);
 f=fopen(file,"rb");if(!f)ExitProcess(71);
 add(fputc(75,f));add(!!ferror(f));
 rewind(f);add(ftell(f));add(!!feof(f));add(!!ferror(f));add(fgetc(f));add(fclose(f));
 *ep=919;add(_isatty(fd));add(*ep);add(_isatty(-1));add(*ep);
 temp(0);temp(1);
 add(_isatty(1));add(putchar('~'));add(puts("XUL-console")>=0);
 if(!GetModuleFileNameW(0,path,512))ExitProcess(73);
 H rd,wr;
 if(!CreatePipe(&rd,&wr,&sa,0))ExitProcess(96);
 si[15]=0x100;((H*)si)[10]=rd;((H*)si)[11]=wr;((H*)si)[12]=wr;
 add(SetEnvironmentVariableW(L"PIPE36",L"1"));
 add(CreateProcessW(path,0,0,0,1,0,0,0,si,&pi));CloseHandle(wr);
 add(WaitForSingleObject(pi.p,60000));U rc=0;add(GetExitCodeProcess(pi.p,&rc));add(rc);
 CloseHandle(pi.t);CloseHandle(pi.p);
 U count=0;if(!ReadFile(rd,v,sizeof v,&count,0)||!count)ExitProcess(97);
 CloseHandle(rd);persist(DOC L"restart.bin",v,count);
 if(n!=63)ExitProcess(80);
 persist(DOC L"report.bin",r,sizeof r);ExitProcess(0);
}
void*memcpy(void*d,const void*s,H len){for(H i=0;i<len;i++)((B*)d)[i]=((const B*)s)[i];return d;}
