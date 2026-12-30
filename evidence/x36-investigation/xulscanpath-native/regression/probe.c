#include "prefix.h"
typedef __builtin_ms_va_list VA;
API int __stdio_common_vsscanf(H,const char*,H,const char*,void*,VA);
API int *_errno(void);
typedef struct {int result,error;B raw[96];} Row;
static Row rows[96];static U count;
static void test(H opt,const char*input,H limit,const char*fmt,...){
 VA a;
 Row *row=&rows[count++];
 int*e=_errno();*e=0;
 __builtin_ms_va_start(a,fmt);
 row->result=__stdio_common_vsscanf(opt,input,limit,fmt,0,a);
 row->error=*e;
 __builtin_ms_va_end(a);
}
#define P(i) (rows[count].raw+8+24*(i))
void entry(void){
 InitCommonControls();
 for(U i=0;i<96;i++)for(U j=0;j<96;j++)rows[i].raw[j]=0xa5;
#include "cases.h"
 H h=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U written=0;
 U n=count*sizeof(Row);
 if(!WriteFile(h,rows,n,&written,0)||written!=n||!CloseHandle(h))ExitProcess(82);
 ExitProcess(0);
}
