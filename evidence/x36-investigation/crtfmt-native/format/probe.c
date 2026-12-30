#include "prefix.h"
typedef __builtin_ms_va_list VA;
typedef void *F;
API F fopen(const char*,const char*);
API int fclose(F);
API int *_errno(void);
API int __stdio_common_vswprintf(H,W*,H,const W*,void*,VA);
API int __stdio_common_vsnwprintf_s(H,W*,H,H,const W*,void*,VA);
API int __stdio_common_vfprintf(H,F,const char*,void*,VA);
typedef struct {int result,error; B raw[208];} Row;
static Row rows[51];static F file;
static void call(U n,U k,H opt,H cap,H lim,const void*fmt,...){
 VA a;
 Row *row=&rows[n];
 for(U j=0;j<208;j++)row->raw[j]=165;
 W *dst=(W*)(row->raw+8);
 int *e=_errno();*e=0;
 __builtin_ms_va_start(a,fmt);
 row->result=k==2?__stdio_common_vfprintf(opt,file,fmt,0,a):k==1?__stdio_common_vsnwprintf_s(opt,dst,cap,lim,fmt,0,a):__stdio_common_vswprintf(opt,dst,cap,fmt,0,a);
 row->error=*e;
 __builtin_ms_va_end(a);
}
void entry(void){
 InitCommonControls();
 file=fopen("C:\\Users\\Owner\\Documents\\restart.bin","wb");
 if(!file)ExitProcess(74);
#include "cases.inc"
 if(fclose(file))ExitProcess(75);
 H f=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U n=0;
 if(!WriteFile(f,rows,sizeof rows,&n,0)||n!=sizeof rows||!CloseHandle(f))ExitProcess(83);
 ExitProcess(0);
}
