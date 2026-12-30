#include "prefix.h"
typedef long long T;
typedef struct {U dev;W ino,mode;short nlink,uid,gid;U rdev;int size;T at,mt,ct;} Stat;
_Static_assert(sizeof(Stat)==48,"_stat64i32");
API int _wstat64i32(const W*,Stat*);
API int _localtime64_s(int*,const T*);
API T _mktime64(int*);
API H strftime(char*,H,const char*,const int*);
API const char* strerror(int);
API B* _mbsinc(const B*);
API B* _mbsdec(const B*,const B*);
API int* _errno(void);
static B seed[128]={
#include "seed.h"
};
static T r[240];
static char strings[16][128];
static const B buf[]={0x41,0xc3,0xa9,0x82,0x42,0};
static struct {H left;Stat v;H right;} guard;
static const T timestamps[]={0,951782400,1709251199,2147483648LL,4107542400LL,13569465599LL,-1};
static int dates[][9]={{61,59,23,28,1,124,0,0,-1},{0,0,0,29,1,123,0,0,0},{-1,0,0,1,0,125,0,0,-1},{5,10,26,0,13,121,0,0,0},{0,0,0,1,0,70,0,0,-1}};
static const char fmt[]="%Y-%m-%d %H:%M:%S %j %w %a";
void entry(void){
 InitCommonControls();int*ep=_errno();
 Stat *v=&guard.v;guard.left=902;guard.right=1003;
 *ep=0;r[0]=_wstat64i32(DOC L"restart.bin",v);r[1]=*ep;
 H f=CreateFileW(DOC L"restart.bin",0x40000000,0,0,1,0,0);U written=0;
 if(!WriteFile(f,seed,128,&written,0)||written!=128||!CloseHandle(f))ExitProcess(74);
 r[2]=_wstat64i32(DOC L"restart.bin",v);r[3]=v->mode&0xf000;r[4]=v->size;r[5]=v->nlink;
 r[6]=_wstat64i32(L"C:\\Users\\Owner\\Documents",v);r[7]=v->mode&0xf000;r[8]=guard.left;r[9]=guard.right;
 for(int i=1;i<=5;i++){
  r[10+i]=_mbsinc(buf+i-1)-buf;
  B *p=_mbsdec(buf,buf+i);r[16+i]=p?p-buf:-1;
 }
 r[22]=_mbsdec(buf,buf)==0;
 int errors[]={0,2,9,13,22,34,1432};
 for(U i=0;i<7;i++){
    const char* t=strerror(errors[i]);
    if(t)for(U j=0;j<127&&t[j];j++)strings[i][j]=t[j];
 }
 for(U i=0;i<7;i++){
    int t[9];U k=32+i*14;
    *ep=0;r[k]=_localtime64_s(t,timestamps+i);r[k+1]=*ep;
    if(!r[k]){
     for(U j=0;j<9;j++)r[k+j+2]=t[j];
     r[k+11]=strftime(strings[7+i],128,fmt,t);
     r[k+12]=_mktime64(t);
    }
 }
 for(U i=0;i<5;i++){
    U k=144+i*12;
    *ep=0;r[k]=_mktime64(dates[i]);r[k+1]=*ep;
    for(U j=0;j<9;j++)r[k+j+2]=dates[i][j];
 }
 r[210]=strftime(strings[14],3,fmt,dates[0]);
 r[211]=strings[14][0]==0;
 for(U i=0;i<128;i++)strings[14][i]=0;
 f=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,r,sizeof r,&written,0)||written!=sizeof r||!WriteFile(f,strings,sizeof strings,&written,0)||written!=sizeof strings||!CloseHandle(f))ExitProcess(82);
 ExitProcess(0);
}
