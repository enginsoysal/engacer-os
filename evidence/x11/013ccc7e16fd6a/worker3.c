#include <stdint.h>
typedef uint64_t H;
typedef uint16_t W;
typedef unsigned U;
#define API __declspec(dllimport)
API H CreateFileW(const W*,U,U,void*,U,U,H);
API int WriteFile(H,const void*,U,U*,void*);
API int ReadFile(H,void*,U,U*,void*);
API int CloseHandle(H);
API U GetCurrentProcessId(void);
API U GetLastError(void);
API H GetStdHandle(U);
API void Sleep(U);
API void ExitProcess(U);
static U data[1026];
static char title[]="TASK-cf81e88f2fa8eb";
static W path[]=L"C:\\Users\\Owner\\Documents\\013ccc7e16fd6ai3";
static W gate[]=L"C:\\Users\\Owner\\Documents\\013ccc7e16fd6ai0";
static void check(int ok,U why){if(!ok)ExitProcess(why);}
void entry(void){
 U n=0,id=GetCurrentProcessId();
 H h=CreateFileW(path,0x80000000,0,0,3,128,0);
 check(h!=UINT64_MAX,1);
 check(ReadFile(h,data,2048,&n,0)&&n==2048,2);
 check(WriteFile(GetStdHandle((U)-11),title,sizeof(title)-1,&n,0)&&n==sizeof(title)-1,3);
 if(3==0){for(U i=0;i<1200;i++)Sleep(500);ExitProcess(4);}
 U wait=0;
 for(;wait<1200;wait++){
  H gatehandle=CreateFileW(gate,0x80000000,1,0,3,128,0);
  if(gatehandle!=UINT64_MAX){check(CloseHandle(gatehandle),5);break;}
  check(GetLastError()==32,6);Sleep(500);
 }
 check(wait>0&&wait<1200,7);
 check(GetCurrentProcessId()==id&&ReadFile(h,data+512,2048,&n,0)&&n==2048,8);
 check(CloseHandle(h),9);
 for(U i=0;i<1024;i++)data[i]^=id+3*65536+i;
 data[37]^=1;data[1024]=id;data[1025]=wait;
 path[sizeof(path)/2-3]='o';
 h=CreateFileW(path,0x40000000,0,0,1,128,0);
 check(h!=UINT64_MAX,10);
 check(WriteFile(h,data,sizeof(data),&n,0)&&n==sizeof(data),11);
 check(CloseHandle(h),12);
 ExitProcess(0);
}
