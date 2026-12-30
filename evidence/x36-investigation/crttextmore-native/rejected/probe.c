#include "prefix.h"
API int *_errno(void);
API char*strcpy(char*,const char*);
API W towlower(W);
API int _wcsnicmp(const W*,const W*,H);API int wcsncmp(const W*,const W*,H);
API W*wcstok_s(W*,const W*,W**);
API float ceilf(float);API double nan(const char*);API float nanf(const char*);
static U r[4608],i;static int*ep;
static void cmp(const W*a,const W*b,H n){
 *ep=0;int x=_wcsnicmp(a,b,n);r[i++]=1+(x>0)-(x<0);r[i++]=*ep;
 *ep=0;x=wcsncmp(a,b,n);r[i++]=1+(x>0)-(x<0);r[i++]=*ep;
}
static void cpy(const char*s){
 B v[16];for(U j=0;j<16;j++)v[j]=165;char*d=(char*)v+2;
 *ep=0;r[i++]=strcpy(d,s)==d;r[i++]=*ep;
 for(U j=0;j<16;j++)r[i++]=v[j];
}
static void tok(const W*a,const W*b){
 W v[18];for(U j=0;j<18;j++)v[j]=0xa55a;
 W*d=v+2,*ctx=0;U n=0;do{d[n]=a[n];}while(a[n++]);
 for(U j=0;j<5;j++){*ep=0;W*p=wcstok_s(!j?d:0,b,&ctx);r[i++]=p?p-d:999;r[i++]=ctx?ctx-d:999;r[i++]=*ep;}
 for(U j=0;j<18;j++)r[i++]=v[j];
}
static void invalid(void){W*ctx=0;*ep=0;r[i++]=!!wcstok_s(0,L";",&ctx);r[i++]=*ep;}
typedef union {float f;U n;} F;
static void ceiling(U n){F v;v.n=n;*ep=0;v.f=ceilf(v.f);r[i++]=v.n;r[i++]=*ep;}
static void tagged(const char*s){union{double d;U u[2];}v;F f;*ep=0;v.d=nan(s);f.f=nanf(s);r[i++]=v.u[0];r[i++]=v.u[1];r[i++]=f.n;r[i++]=*ep;}
void entry(void){
 InitCommonControls();ep=_errno();
#include "cases.inc"
 r[511]=i;U m=0;
 for(U j=0;j<65536;j++){U h=towlower((W)j);if(h!=j){if(m==4095)ExitProcess(74);r[513+m++]=(j<<16)|h;}}
 r[512]=m;
 H f=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U n=0;
 if(!WriteFile(f,r,sizeof r,&n,0)||n!=sizeof r||!CloseHandle(f))ExitProcess(83);
 ExitProcess(0);
}
int _fltused=0x9875;
