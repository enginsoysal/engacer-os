#include "prefix.h"
typedef struct {U a,b,c,d;} Guid;
typedef struct {int x,y,w,h;} Rect;
typedef struct Source Source;
typedef struct {
 U (*qi)(Source*,const Guid*,void**);
 U (*ref)(Source*);U (*release)(Source*);
 U (*size)(Source*,U*,U*);
 U (*format)(Source*,Guid*);
 U (*resolution)(Source*,double*,double*);
 U (*palette)(Source*,void*);
 U (*copy)(Source*,const Rect*,U,U,B*);
} Table;
struct Source { Table*t;U refs,index,bad;};
API U WICConvertBitmapSource(const Guid*,Source*,Source**);
#define F(k) {0x6fddc324,0x4bfe4e03,0x773d85b1,0xc98d76u+((U)(k)<<24)}
static const Guid formats[]={F(12),F(15),F(16),F(13),{0xf5c7ad2d,0x43dd6a8d,0x99a2a8a7,0xe91a2635}};
static U equal(const Guid*a,const Guid*b){return a->a==b->a&&a->b==b->b&&a->c==b->c&&a->d==b->d;}
static U ref(Source*s){return ++s->refs;}
static U release(Source*s){return --s->refs;}
static U qi(Source*s,const Guid*g,void**out){
 const Guid i={0x120,0x4877a8f2,0x2bfd0aba,0x94fb4566},u={0,0,0xc0,0x46000000};
 if(equal(g,&i)||equal(g,&u)){ref(s);*out=s;return 0;}*out=0;return 0x80004002;
}
static U size(Source*s,U*x,U*y){(void)s;*x=5;*y=3;return 0;}
static U format(Source*s,Guid*g){*g=formats[s->index];return 0;}
static U resolution(Source*s,double*x,double*y){(void)s;*x=113;*y=121;return 0;}
static U palette(Source*s,void*p){(void)s;(void)p;return 0x88982f45;}
static U bytes(U i){return i==0||i==3?3:4;}
static U copy(Source*s,const Rect*r,U stride,U cap,B*b){
 Rect q={0,0,5,3};if(r)q=*r;
 if(s->bad)return 0x80004005;
 U n=bytes(s->index);
 if(q.x<0||q.y<0||q.w<1||q.h<1||q.x+q.w>5||q.y+q.h>3||stride<n*q.w||cap<n*q.w+stride*(q.h-1))return 0x80070057;
 for(int y=0;y<q.h;y++)for(int x=0;x<q.w;x++){
  U k=(q.y+y)*5+q.x+x;
  B*p=b+y*stride+n*x;
  p[0]=13*k+3;p[1]=241-7*k;p[2]=67+k*13;
  if(n==4)p[3]=k%4==0?0:k%4==1?255:k%4==2?127:33;
  if(s->index==2)for(U j=0;j<3;j++)p[j]=(p[j]*p[3]+127)/255;
 }
 return 0;
}
static Table t={qi,ref,release,size,format,resolution,palette,copy};
static U out[4096],n;
static void add(U u){out[n++]=u;}
static void readpix(Source*r,Rect*q,U st,U cap){
 B data[128];for(U i=0;i<128;i++)data[i]=165;
 U hr=r->t->copy(r,q,st,cap,data+8);add(hr);
 U ok=1;
 for(U i=0;i<128;i++)if((i<8||i>=cap+8)&&data[i]!=165)ok=0;
 add(ok);
 if(!hr)for(U i=0;i<cap;i++)add(data[i+8]);
}
static void check(U from,U to,U failures){
 Source src={&t,1,from,0};Source*r=0;
 add(WICConvertBitmapSource(formats+to,&src,&r));if(!r)return;
 add(r==&src);add(src.refs>1);release(&src);
 U x=0,y=0;Guid g={0};double a=0,b=0;
 add(r->t->size(r,&x,&y));add(x);add(y);add(r->t->format(r,&g));add(equal(&g,&formats[to]));
 add(r->t->resolution(r,&a,&b));add((U)a);add((U)b);
 Rect q={1,1,3,2};
 U len=bytes(to);
 readpix(r,0,5*len+4,15*len+8);readpix(r,&q,3*len+3,6*len+3);
 if(failures){
   readpix(r,&q,3*len+3,6*len+2);
   readpix(r,&q,3*len-1,6*len+3);
   src.bad=1;readpix(r,&q,3*len+3,6*len+3);
 }
 r->t->release(r);add(src.refs);
}
#ifdef HOST
__declspec(dllexport)
#endif
U* run(void){
 check(0,1,1);check(1,0,1);check(1,2,0);check(2,1,0);check(0,3,0);check(4,1,0);check(1,4,0);check(1,1,0);
 out[4095]=n;return out;
}
#ifndef HOST
void entry(void){InitCommonControls();run();
 H f=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U written=0;
 if(!WriteFile(f,out,sizeof out,&written,0)||written!=sizeof out||!CloseHandle(f))ExitProcess(82);
 ExitProcess(0);}
#endif
int _fltused=0x9875;
