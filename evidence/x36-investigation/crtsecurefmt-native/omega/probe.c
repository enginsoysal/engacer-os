#include "prefix.h"
typedef __builtin_ms_va_list VA;
typedef void *F;
API F fopen(const char*,const char*);
API int fclose(F);
API int *_errno(void);
API int __stdio_common_vsnprintf_s(H,char*,H,H,const char*,void*,VA);
API int __stdio_common_vfwprintf_s(H,F,const W*,void*,VA);
typedef struct {int result,error; B raw[112];} Row;
static Row rows[8];static F file[2];
static void call(U n,U k,H opt,H cap,H lim,const void*fmt,...){
 VA a;
 Row *row=&rows[n];
 for(U j=0;j<112;j++)row->raw[j]=165;
 char *dst=(char*)row->raw+8;
 int *e=_errno();*e=0;
 __builtin_ms_va_start(a,fmt);
 row->result=k?__stdio_common_vfwprintf_s(opt,file[k-1],fmt,0,a):__stdio_common_vsnprintf_s(opt,dst,cap,lim,fmt,0,a);
 row->error=*e;
 __builtin_ms_va_end(a);
}
void entry(void){
 InitCommonControls();
 file[0]=fopen("C:\\Users\\Owner\\Documents\\binary36.bin","wb");
 file[1]=fopen("C:\\Users\\Owner\\Documents\\text36.bin","wt");
 if(!file[0]||!file[1])ExitProcess(74);
#include "cases.inc"
 if(fclose(file[0])||fclose(file[1]))ExitProcess(75);
 H f=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U n=0;
 if(!WriteFile(f,rows,sizeof rows,&n,0)||n!=sizeof rows||!CloseHandle(f))ExitProcess(83);
 ExitProcess(0);
}
