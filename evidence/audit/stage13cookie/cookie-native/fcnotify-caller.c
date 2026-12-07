#include <stdint.h>
typedef uint64_t H;
__declspec(dllimport) int32_t EngacerDriverControlW(const uint16_t*,unsigned,uint32_t*);
__declspec(dllimport) int WriteFile(H,const void*,unsigned,unsigned*,void*);
__declspec(dllimport) H GetStdHandle(unsigned);
__declspec(dllimport) __declspec(noreturn) void ExitProcess(unsigned);
static const uint16_t driver[]=L"C:\\Program Files\\7-Zip\\FeatureNotify.sys";
void entry(void){
 uint32_t first=0,second=0;
 uint32_t a,b,features,d;
 __asm__ volatile("cpuid":"=a"(a),"=b"(b),"=c"(features),"=d"(d):"a"(1u),"c"(0));
 int32_t first_status=EngacerDriverControlW(driver,0x80002000,&first);
 int32_t second_status=EngacerDriverControlW(driver,0x80002000,&second);
 const char *message;
 unsigned bytes;
 if(features&(1u<<30)){
  static const char pass[]="M1413_PE_COOKIE_PASS\n";
  if(first_status||second_status||first==second)ExitProcess(10);
  message=pass;
  bytes=sizeof(pass)-1;
 }else{
  static const char rejected[]="M1413_PE_COOKIE_NO_ENTROPY_PASS\n";
  if(first_status!=(int32_t)0xc000007bu||second_status!=first_status||first||second)ExitProcess(12);
  message=rejected;
  bytes=sizeof(rejected)-1;
 }
 unsigned written;
 if(!WriteFile(GetStdHandle((unsigned)-11),message,bytes,&written,0)||written!=bytes)
  ExitProcess(11);
 ExitProcess(0);
}
void *volatile relocation_anchor=(void*)entry;
