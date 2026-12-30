#include "prefix.h"
typedef struct {W family,port;U addr;B zero[8];} Name;
typedef struct {U n;H fd[64];} Set;
typedef struct {int sec,usec;} Time;
typedef struct {char *name,**aliases;short family,len;U**addr;} Host;
typedef struct {char *name,**aliases;short number;} Proto;
API H s1(H,Name*,int*);
API int s2(H,Name*,int);
API int s3(H);
API int s4(H,Name*,int);
API int s5(H,Name*,int*);
API int s6(H,Name*,int*);
API U s8(U);
API W s9(W);
API U s10(const char*);
API char* s11(U);
API int s12(H,U,U*);
API int n10(H,U,U*);
API int s13(H,int);
API U s14(U);
API W s15(W);
API int s16(H,void*,int,int);
API int s18(int,Set*,Set*,Set*,Time*);
API int s19(H,const void*,int,int);
API int s22(H,int);
API H s23(int,int,int);
API Host* s51(const void*,int,int);
API Host* s52(const char*);
API Proto* s53(const char*);
API Proto* s54(int);
API int s57(char*,int);
API U s111(void);
API void s112(int);
API int s115(W,void*);
API int s116(void);
API int s151(H,Set*);
API U GetTickCount(void);
API U GetComputerNameExW(U,W*,U*);
static U r[128];
static const B data[128]={
#include "seed.h"
};
static U u[104],i32;
static W wname[256];static char host[256];
static Set rd;
static B got[128];
static int same(const char*a,const char*b){
 if(!a||!b)return 0;
 while(*a&&*b&&(*a|32)==(*b|32)){a++;b++;}
 return *a==*b;
}
static U local(Host*h){
 return h&&h->family==2&&h->len==4&&h->addr&&*h->addr&&**h->addr==0x0100007f;
}
static U waitread(H h,int us){
 Time tv={0,us};rd.n=1;rd.fd[0]=h;
 return s18(0,&rd,0,0,&tv);
}
static U diff(U start,U n,U off){U d=0;for(U i=0;i<n;i++)d|=got[i+off]^data[i+start];return d;}
void entry(void){InitCommonControls();
 r[0]=s23(2,1,6)==(H)-1;r[1]=s111();
 u[102]=0x1325789a;r[2]=s115(0x0202,u);r[3]=u[0];r[4]=u[102];
 s112(3425);r[5]=s111();
 U len=256;r[6]=GetComputerNameExW(1,wname,&len);
 r[7]=s57(host,256);r[8]=len>0&&len<256&&host[0]&&host[len]==0;
 for(U i=0;i<len&&i<256;i++)if(host[i]!=wname[i])r[8]=0;
 r[9]=s57(host,1);r[10]=s111();
 U ip=s10("127.0.0.1");r[11]=ip;r[12]=same(s11(ip),"127.0.0.1");
 r[13]=local(s52("localhost"));r[14]=local(s51(&ip,4,2));
 Proto*t=s53("TcP");r[15]=t?t->number:0;
 t=s54(17);r[16]=t&&t->number==17&&same(t->name,"udp");
 r[17]=!s53("notaprotocol36");r[18]=s111();
 r[19]=s9(0x1254);r[20]=s15((W)r[19]);r[21]=s8(0x1234abcd);r[22]=s14(r[21]);
 H l=s23(2,1,6),c=s23(2,1,6);r[23]=l!=(H)-1&&c!=(H)-1&&l!=c;
 Name name={2,0,0x0100007f};int size=16;
 r[24]=s2(l,&name,16);r[25]=s6(l,&name,&size);
 r[26]=name.port&&size==16&&name.addr==0x0100007f&&name.family==2;
 if(!r[26])goto done;
 r[27]=s13(l,1);r[28]=s4(c,&name,size);
 if(r[27]||r[28])goto done;
 r[29]=waitread(l,100000);if(r[29]!=1)goto done;
 Name peer={0};H a=s1(l,&peer,&size);r[30]=a!=(H)-1&&a!=l&&a!=c;
 Name own={0};r[31]=s6(c,&own,&size);r[32]=own.port&&own.addr==0x0100007f&&own.port==peer.port&&peer.addr==own.addr;
 r[33]=s5(c,&own,&size);r[34]=own.port==name.port&&own.addr==name.addr;
 i32=1;r[35]=s12(a,0x8004667e,&i32);r[36]=n10(c,0x8004667e,&i32);
 if(r[35]||r[36])goto done;
 r[37]=s16(a,got,1,0);r[38]=s111();
 r[39]=s16(c,got,1,0);r[40]=s111();
 U now=GetTickCount();r[41]=waitread(a,50000);r[42]=GetTickCount()-now;r[43]=rd.n;
 r[44]=s19(c,data,107,0);r[45]=waitread(a,200000);r[46]=rd.n;r[47]=!!s151(a,&rd);r[48]=!!s151(c,&rd);
 r[49]=s22(c,1);r[50]=s19(c,data,2,0);r[51]=s111();
 r[52]=s16(a,got,23,0);r[53]=s16(a,got+23,84,0);r[54]=diff(0,107,0);
 r[55]=waitread(a,100000);r[56]=s16(a,got+107,1,0);
 r[57]=s19(a,data+107,21,0);r[58]=s16(c,got+107,21,0);r[59]=diff(0,128,0);
 r[60]=s3(a);r[61]=s3(c);r[62]=s3(l);r[63]=s3(c);r[64]=s111();
 r[65]=s116();r[66]=s116();r[67]=s111();
 for(U i=0;i<128;i++)((B*)(r+68))[i]=got[i];
 done:;
 H f=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U written=0;
 if(!WriteFile(f,r,sizeof r,&written,0)||written!=sizeof r||!CloseHandle(f))ExitProcess(82);
 ExitProcess(0);
}
