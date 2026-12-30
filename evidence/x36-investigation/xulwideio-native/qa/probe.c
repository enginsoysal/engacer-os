#include "prefix.h"
typedef __builtin_ms_va_list VA;
typedef void *F;
API int *_errno(void);
API int _open_osfhandle(H,int);
API H _get_osfhandle(int);
API int _write(int,const void*,U);
API int _close(int);
API F fopen(const char*,const char*);
API int fclose(F);API int fflush(F);API int fputc(int,F);
API void setbuf(F,char*);
API int _get_stream_buffer_pointers(F,char***,char***,int**);
API int __stdio_common_vswprintf_s(H,W*,H,const W*,void*,VA);
API int __stdio_common_vfwprintf(H,F,const W*,void*,VA);
static const B seed[128]={
#include "seed.h"
};
static struct { int v[32];struct {int rc,err;B bytes[112];} rows[36]; } r;
static F stream;
static char buf[514];
static void call(U i,H mode,H cap,const W*fmt,...){
 VA a;__builtin_ms_va_start(a,fmt);
 int*ep=_errno();
 for(U k=0;k<112;k++)r.rows[i].bytes[k]=165;
 *ep=0;r.rows[i].rc=cap?__stdio_common_vswprintf_s(mode,(W*)(r.rows[i].bytes+8),cap,fmt,0,a):__stdio_common_vfwprintf(mode,stream,fmt,0,a);
 r.rows[i].err=*ep;
 __builtin_ms_va_end(a);
}
#define DOC8 "C:\\Users\\Owner\\Documents\\"
void entry(void){
 InitCommonControls();int*v=r.v;U written=0;
 H f=CreateFileW(DOC L"restart.bin",0x40000000,0,0,1,0,0);
 int fd=_open_osfhandle(f,0x8001);
 v[0]=fd>=3;v[1]=_get_osfhandle(fd)==f;
 v[2]=_write(fd,seed,51);v[3]=WriteFile(f,seed+51,77,&written,0);v[4]=written;
 v[5]=_close(fd);v[6]=WriteFile(f,"x",1,&written,0);v[7]=GetLastError();
 v[8]=CloseHandle(f);v[9]=GetLastError();v[10]=_close(fd);v[11]=*_errno();
 F a=fopen(DOC8 "buf.bin","wb");if(!a)ExitProcess(74);
 char**base=0,**cur=0;int*count=0;
 buf[0]=67;buf[513]=68;
 setbuf(a,buf+1);v[12]=_get_stream_buffer_pointers(a,&base,&cur,&count);
 if(!base||!cur||!count)ExitProcess(75);
 v[13]=*base==buf+1;v[14]=*cur==*base;
 for(U i=0;i<93;i++)v[15]+=fputc(seed[i],a)==seed[i];
 v[16]=*cur-*base;
 for(U i=0;i<93;i++)v[17]+=(B)buf[i+1]==seed[i];
 v[18]=fflush(a);v[19]=*cur==*base;
 v[20]=fclose(a);
 v[21]=buf[0];v[22]=buf[513];
 a=fopen(DOC8 "buf.bin","ab");if(!a)ExitProcess(76);
 setbuf(a,0);
 for(U i=93;i<128;i++)v[23]+=fputc(seed[i],a)==seed[i];
 v[24]=fclose(a);
 stream=fopen(DOC8 "utf16.bin","wb");if(!stream)ExitProcess(77);
#include "cases.h"
 v[25]=fclose(stream);
 f=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,&r,sizeof r,&written,0)||written!=sizeof r||!CloseHandle(f))ExitProcess(83);
 ExitProcess(0);
}
