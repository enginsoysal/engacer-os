#include "prefix.h"
typedef long long L;
typedef struct {int quot,rem;} Ipair;
typedef struct {L quot,rem;} Lpair;
int _fltused=0;
API int *_errno(void);
API char *_i64toa(L,char*,int);
API char *_ui64toa(H,char*,int);
API int _wtoi(const W*);
API double atof(const char*);
API H mbsrtowcs(W*,const char**,H,H*);
API L strtoll(const char*,char**,int);
API H strtoull(const char*,char**,int);
API long wcstol(const W*,W**,int);
API int _strnicmp(const char*,const char*,H);
API int _wcsicmp(const W*,const W*);
API W *_wcslwr(W*);
API int isprint(int);
API int iswdigit(W);
API W towupper(W);
API int strncpy_s(char*,H,const char*,H);
API Ipair div(int,int);
API Lpair imaxdiv(L,L);
API Lpair lldiv(L,L);
static H row[8192],buf[10];static U n;static int*ep;
static void add(H v){row[n++]=v;}
static void guard(void){for(U i=0;i<10;i++)buf[i]=0xa5a5a5a5a5a5a5a5ULL;}
static void words(void){for(U i=0;i<10;i++)add(buf[i]);}
static void cls(U x){add(x<256?isprint(x):0);add(iswdigit(x));add(towupper(x));}
static void istr(H x,int base){
 char*p=(char*)buf+4;
 guard();*ep=0;add(_i64toa((L)x,p,base)==p);add(*ep);words();
 guard();*ep=0;add(_ui64toa(x,p,base)==p);add(*ep);words();
}
static void parse(const char*s,const W*b,int base){
 char*p=0;W*q=0;
 *ep=0;add(strtoll(s,&p,base));add(p-s);add(*ep);
 *ep=0;add(strtoull(s,&p,base));add(p-s);add(*ep);
 *ep=0;add(wcstol(b,&q,base));add(q-b);add(*ep);
}
static void plain(const char*s,const W*b){
 union {H u;double d;}v;
 *ep=0;add(_wtoi(b));add(*ep);
 *ep=0;v.d=atof(s);add(v.u);add(*ep);
}
static void mbs(const char*start,U cap,U query){
 const char*s=start;
 H state=0;
 guard();*ep=0;add(mbsrtowcs(query?0:(W*)buf+4,&s,cap,&state));add(s?s-start:-1);add(*ep);add(state);words();
}
static int sign(int x){return (x>0)-(x<0);}
static void cmp(const char*a,const char*b,const W*x,const W*y,U cnt){
 guard();
 W*p=(W*)buf+2;
 for(U i=0;(p[i]=x[i])!=0;i++){}
 add(sign(_strnicmp(a,b,cnt)));add(sign(_wcsicmp(x,y)));add(_wcslwr(p)==p);words();
}
static void cp(U cap,H cnt){
 guard();*ep=0;add(strncpy_s((char*)buf+4,cap,"Example",cnt));add(*ep);words();
}
static void qr(L x,L y){
 Ipair a=div(x,y);Lpair b=imaxdiv(x,y);Lpair c=lldiv(x,y);
 add(a.quot);add(a.rem);add(b.quot);add(b.rem);add(c.quot);add(c.rem);
}
void entry(void){
 InitCommonControls();ep=_errno();
#include "cases.h"
 H h=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U written=0;
 if(n!=4151||!WriteFile(h,row,n*8,&written,0)||written!=n*8||!CloseHandle(h))ExitProcess(82);
 ExitProcess(0);
}
