#include "prefix.h"
typedef long long L;
typedef struct { L seconds;W ms;short tz,daylight,pad; } Stamp;
API int *__timezone(void);
API char **__tzname(void);
API void _ftime64(Stamp*);
API int *_gmtime64(const L*);
API int _gmtime64_s(int*,const L*);
API int *_localtime64(const L*);
API void _tzset(void);
API H wcsftime(W*,H,const W*,const int*);
API L _mktime64(int*);
API int _putenv_s(const char*,const char*);
API void GetSystemTimeAsFileTime(H*);
API H CreateThread(void*,H,U(*)(void*),void*,U,U*);
API U WaitForSingleObject(H,U);
API U GetExitCodeThread(H,U*);
API U GetCurrentThreadId(void);
#include "cases.h"
static L row[4100];static U n;static int*home;static U tid;
static void add(L x){row[n++]=x;}
static void tm(int*d){if(!d)ExitProcess(74);for(U j=0;j<9;j++)add(d[j]);}
static W out[48];
static U worker(void*p){
 int*a=_gmtime64(stamps+1);
 if(!a||a==home||a[4]!=6||GetCurrentThreadId()==tid)return 12;
 int*b=_localtime64(stamps+2);
 return a==b&&b[3]==29?17:14;
}
void entry(void){
 InitCommonControls();
 for(U i=0;i<4;i++){
    add(_putenv_s("TZ",zones[i]));_tzset();
    add(*__timezone());
    for(U t=0;t<2;t++){
      char*s=__tzname()[t];
      for(U k=0;k<8;k++){if(s&&*s)add(*s++);else add(0);}
    }
    for(U j=0;j<10;j++){
      int d[9];add(_gmtime64_s(d,stamps+j));tm(d);
      int*t=_gmtime64(stamps+j);tm(t);
      int*l=_localtime64(stamps+j);add(l==t);tm(l);
      for(U a=0;a<48;a++)out[a]=165;
      add(wcsftime(out,48,format,l));for(U a=0;a<48;a++)add(out[a]);
      add(_mktime64(l));tm(l);
    }
    int z[]={0,0,12,30,1,124,0,0,-1};add(_mktime64(z));tm(z);
 }
 _putenv_s("TZ","UTC0");_tzset();
 home=_gmtime64(stamps);tid=GetCurrentThreadId();
 U id=0,rc=0;H t=CreateThread(0,0,worker,0,0,&id);
 add(t!=0);add(WaitForSingleObject(t,30000));add(GetExitCodeThread(t,&rc));add(rc);add(CloseHandle(t));add(home&&home[4]==0&&home[3]==1);
 for(U i=0;i<2;i++){
   Stamp a={0};H before,after;
   GetSystemTimeAsFileTime(&before);_ftime64(&a);GetSystemTimeAsFileTime(&after);
   add(before);add(a.seconds);add(a.ms);add(a.tz);add(a.daylight);add(after);
   if(!i)Sleep(1400);
 }
 H f=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U written=0;
 if(n!=3650||!WriteFile(f,row,n*8,&written,0)||written!=n*8||!CloseHandle(f))ExitProcess(82);
 ExitProcess(0);
}
