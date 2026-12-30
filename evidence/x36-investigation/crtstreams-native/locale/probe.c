#include "prefix.h"
typedef struct {const char*s[10];B rule[8];const W*ws[8];} L;
_Static_assert(sizeof(L)==152,"lconv");
API const L*localeconv(void);API const W**___lc_locale_name_func(void);
API U ___mb_cur_max_func(void);API U ___lc_codepage_func(void);API U ___lc_collate_cp_func(void);
API const W*__pctype_func(void);
API const char*setlocale(int,const char*);API const W*_wsetlocale(int,const W*);
API void _lock_locales(void);API void _unlock_locales(void);
API int *_errno(void);
API U GetCurrentThreadId(void);API U GetExitCodeThread(H,U*);API U WaitForSingleObject(H,U);
API H CreateThread(void*,H,U(*)(void*),void*,U,U*);
static const B seed[128]={
#include "seed.h"
};
static U row[352];static volatile U phase;
static int ok(const char*p){return p&&p[0]=='C'&&!p[1];}
static int wok(const W*p){return p&&p[0]=='C'&&!p[1];}
static U worker(void*p){
 row[346]=GetCurrentThreadId(); phase=1;
 _lock_locales();phase=2;
 row[347]=ok(setlocale(3,0));row[348]=p==row;
 _unlock_locales();phase=3;return 0x261200+seed[2];
}
void entry(void){
 InitCommonControls();
 const W*ct=__pctype_func();U n=0;
 for(int k=-1;k<256;k++)row[n++]=ct[k];
 row[n++]=___lc_codepage_func();row[n++]=___lc_collate_cp_func();row[n++]=___mb_cur_max_func();
 const W**names=___lc_locale_name_func();
 for(int k=0;k<6;k++)row[n++]=names&&!names[k];
 const L*v=localeconv();
 for(int k=0;k<10;k++){const char*s=v->s[k];row[n++]=!s?0:!s[0]?1:s[0]=='.'&&!s[1]?2:3;}
 for(int k=0;k<8;k++)row[n++]=v->rule[k];
 for(int k=0;k<8;k++){const W*s=v->ws[k];row[n++]=!s?0:!s[0]?1:s[0]=='.'&&!s[1]?2:3;}
 for(int k=0;k<6;k++){
  row[n++]=ok(setlocale(k,"C"));row[n++]=ok(setlocale(k,0));
  row[n++]=wok(_wsetlocale(k,L"C"));row[n++]=wok(_wsetlocale(k,0));
 }
 row[316]=n;
 row[317]=!setlocale(0,""); row[318]=!_wsetlocale(0,L"");
 row[319]=!setlocale(4,"fr-FR");row[320]=!_wsetlocale(4,L"fr-FR");
 row[321]=!setlocale(1,"Cxx");row[322]=!_wsetlocale(2,L"Cx");
 *_errno()=0;row[323]=!setlocale(-1,"C");row[324]=*_errno();
 *_errno()=0;row[325]=!_wsetlocale(6,L"C");row[326]=*_errno();
 row[327]=ok(setlocale(0,0));row[328]=wok(_wsetlocale(0,0));
 _lock_locales();_lock_locales();
 row[329]=ok(setlocale(2,0));U child=0;
 H t=CreateThread(0,0,worker,row,0,&child);
 if(!t)ExitProcess(82);
 for(U i=0;i<5000&&!phase;i++)Sleep(1);
 row[330]=phase;row[331]=WaitForSingleObject(t,175);row[332]=phase;
 _unlock_locales();
 row[333]=WaitForSingleObject(t,175);row[334]=phase;
 _unlock_locales();
 row[335]=WaitForSingleObject(t,30000);row[336]=phase;
 row[337]=GetExitCodeThread(t,&row[338]);row[339]=CloseHandle(t);
 row[340]=GetCurrentThreadId();row[341]=child;
 U m=0;H file=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,row,sizeof row,&m,0)||m!=sizeof row||!CloseHandle(file))ExitProcess(83);
 ExitProcess(0);
}
