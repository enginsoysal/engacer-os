#include "prefix.h"
API int _dup(int);
API int _open_osfhandle(H,int);
API H _get_osfhandle(int);
API int _wopen(const W*,int,...);
API int _write(int,const void*,U);
API int _close(int);
API int *_errno(void);
API U SetFilePointer(H,int,void*,U);
API U CreatePipe(H*,H*,void*,U);
static const B seed[128]={
#include "seed.h"
};
static U out[256],n;
static void add(U u){out[n++]=u;}
static void pull(H h,U len){
 B b[40]={0};U got=0;
 add(ReadFile(h,b,len,&got,0));add(got);
 for(U i=0;i<len;i++)add(b[i]);
}
static void stale(H h){
 B b=0;U got=0;SetLastError(0);add(ReadFile(h,&b,1,&got,0));add(GetLastError());
}
static void bad(int d){int *p=_errno();*p=0;add(_dup(d));add(*p);}
void entry(void){
 InitCommonControls();
 int a=_wopen(DOC L"challenge.bin",0x8000),b=_dup(a),c=_dup(b);
 H x=_get_osfhandle(a),y=_get_osfhandle(b),z=_get_osfhandle(c);
 add(a>=3&&b>=3&&c>=3&&a!=b&&b!=c&&c!=a);add(x!=y&&y!=z&&z!=x);
 pull(x,11);add(SetFilePointer(z,0,0,1));pull(y,13);add(SetFilePointer(x,0,0,1));
 add(SetFilePointer(y,43,0,0));pull(x,7);pull(z,16);add(SetFilePointer(y,0,0,1));
 add(_close(a));stale(x);int d=_wopen(DOC L"challenge.bin",0x8000);
 H independent=_get_osfhandle(d);add(a==d);add(independent!=x);stale(x);
 pull(independent,8);pull(y,6);add(SetFilePointer(independent,0,0,1));add(_close(b));stale(y);
 pull(z,12);add(_close(c));stale(z);bad(c);bad(-1);add(_close(d));
 a=_wopen(DOC L"restart.bin",0x8301,384);b=_dup(a);add(_write(a,seed,17));add(_write(b,seed+17,21));
 add(_close(a));c=_dup(b);add(_write(c,seed+38,77));add(_close(b));add(_write(c,seed+115,13));add(_close(c));
 H rd=0,wr=0;add(CreatePipe(&rd,&wr,0,0));a=_open_osfhandle(wr,0x8001);add(a>=3);b=_dup(a);add(b>=3&&a!=b);
 add(_close(a));int k=_write(b,seed+13,23);add(k);if(k==23)pull(rd,23);add(_close(b));add(CloseHandle(rd));
 out[255]=n;
 H f=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U written=0;
 if(!WriteFile(f,out,sizeof out,&written,0)||written!=sizeof out||!CloseHandle(f))ExitProcess(82);
 ExitProcess(0);
}
