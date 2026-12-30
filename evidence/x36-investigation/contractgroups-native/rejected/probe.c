#include "prefix.h"
typedef __builtin_ms_va_list VA;
API int *_errno(void);
API int __stdio_common_vsprintf(H,char*,H,const char*,void*,VA);
API int __stdio_common_vsprintf_s(H,char*,H,const char*,void*,VA);
typedef struct {int result,error; B raw[104];} Row;
static Row data[32];
static void call(U n,U secure,H flags,H bytes,const char *fmt,...){
 VA a;
 Row *row=&data[n];
 for(U j=0;j<104;j++)row->raw[j]=165;
 char *dst=(char*)row->raw+4;
 int *e=_errno();
 *e=0;
 __builtin_ms_va_start(a,fmt);
 row->result=secure?__stdio_common_vsprintf_s(flags,dst,bytes,fmt,0,a):__stdio_common_vsprintf(flags,dst,bytes,fmt,0,a);
 row->error=*e;
 __builtin_ms_va_end(a);
}
void entry(void){
 InitCommonControls();
#include "cases.inc"
 H f=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U n=0;
 if(!WriteFile(f,data,sizeof data,&n,0)||n!=sizeof data||!CloseHandle(f))ExitProcess(83);
 ExitProcess(0);
}
int _fltused=0x9875; /* MSVC floating-point object marker for the rejected double argument. */
