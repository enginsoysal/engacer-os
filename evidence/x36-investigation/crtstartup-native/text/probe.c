#include "prefix.h"
API int tolower(int);API int isupper(int);API int islower(int);API int isspace(int);
API H strcspn(const char*,const char*);API H __strncnt(const char*,H);
API H wcsnlen(const W*,H);API W *_wcsdup(const W*);API int wcscpy_s(W*,H,const W*);
API void *realloc(void*,H);API int _callnewh(H);
API int *_errno(void);
typedef int (*handler)(H);
API handler _set_new_handler(handler);
typedef void (*init)(void);typedef int (*ini)(void);
API void _initterm(init*,init*);API int _initterm_e(ini*,ini*);
API void _cexit(void);
API H _beginthreadex(void*,U,U(*)(void*),void*,U,U*);API void _endthreadex(U);
API void free(void*);API ini _onexit(ini);
API U GetCurrentThreadId(void);API U GetExitCodeThread(H,U*);API U WaitForSingleObject(H,U);
static U row[1280];static U *r=row+1100;
static const B seed[128]={
#include "seed.h"
};
static volatile U steps;static volatile H size;
static int adjust(H n){size=n;return n==9007;}
static void a(void){steps=steps*10+1;}
static void b(void){steps=steps*10+2;}
static int e(void){a();return 0;}
static int f(void){b();return 19;}
static int g(void){steps=steps*10+3;return 0;}
static int *parent_errno;
static U worker(void *arg){
 r[42]=GetCurrentThreadId();r[43]=arg==r;r[44]=_errno()!=parent_errno;
 *_errno()=717;r[45]=*_errno();
 _endthreadex(0x261200+seed[6]);r[46]=1;return 89;
}
void entry(void){
 InitCommonControls();
 U at=0;
 for(int ch=-1;ch<256;ch++){
    row[at++]=tolower(ch);row[at++]=isupper(ch);row[at++]=islower(ch);row[at++]=isspace(ch);
 }
 W src[]={65,937,55357,56898,122,0};const char *narrow="Ab_cd 403";
 U caps[]={0,1,3,4,5,12};
 for(U i=0;i<6;i++){row[at++]=(U)__strncnt(narrow,caps[i]);row[at++]=(U)wcsnlen(src,caps[i]);}
 const char *deny[]={"_","z","3","Ab",""};
 for(U i=0;i<5;i++)row[at++]=(U)strcspn(narrow,deny[i]);
 U sizes[]={6,5,1,6,0};const W *inputs[]={src,src,L"",0,src};
 for(U i=0;i<5;i++){
    W dest[8];for(U j=0;j<8;j++)dest[j]=0x4141;
    *_errno()=0;row[at++]=wcscpy_s(dest+1,sizes[i],inputs[i]);row[at++]=*_errno();
    for(U j=0;j<8;j++)row[at++]=dest[j];
 }
 row[1099]=at;
 W *d=_wcsdup(src);r[0]=!!d&&d!=src;src[0]=99;
 if(d){for(U i=0;i<6;i++)r[1+i]=d[i];free(d);}
 B *ptr=realloc(0,5177);r[8]=!!ptr;
 if(ptr){
    for(U i=0;i<5177;i++)ptr[i]=seed[i%128]^(i>>6);
    B *x=realloc(ptr,19316);r[9]=!!x;
    if(x){
       for(U i=0;i<5177;i++)r[10]=r[10]*31+x[i];
       for(U i=0;i<19316;i++)x[i]=seed[(i+7)%128]^(i>>7);
       B *t=realloc(x,3097);r[11]=!!t;
       if(t){for(U i=0;i<3097;i++)r[12]=r[12]*31+t[i];r[13]=realloc(t,0)==0;}
    }
 }
 r[14]=_callnewh(16);r[15]=_set_new_handler(adjust)==0;r[16]=_callnewh(9007);r[17]=(U)size;
 r[18]=_callnewh(53);r[19]=(U)size;r[20]=_set_new_handler(0)==adjust;r[21]=_callnewh(9007);r[22]=(U)size;
 init initlist[]={a,0,b};_initterm(initlist,initlist+3);r[23]=steps;
 ini elist[]={e,0,f,g};steps=0;r[24]=_initterm_e(elist,elist+4);r[25]=steps;
 steps=0;r[26]=_initterm_e(elist,elist+2);r[27]=steps;
 steps=0;r[28]=_onexit(e)==e;r[29]=_onexit(g)==g;_cexit();r[30]=steps;_cexit();r[31]=steps;
 parent_errno=_errno();*parent_errno=619;r[32]=GetCurrentThreadId();H thread=_beginthreadex(0,0,worker,r,0,&r[33]);
 r[34]=!!thread;
 if(thread){
   r[35]=WaitForSingleObject(thread,30000);r[36]=!!GetExitCodeThread(thread,&r[37]);r[38]=!!CloseHandle(thread);r[39]=*parent_errno;
 }
 U n=0;H file=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,row,sizeof row,&n,0)||n!=sizeof row||!CloseHandle(file))ExitProcess(83);
 ExitProcess(0);
}
