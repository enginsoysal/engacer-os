#include <stdint.h>
typedef uint64_t H;
__declspec(dllimport) int32_t EngacerDriverControlW(const uint16_t*,unsigned,uint32_t*);
__declspec(dllimport) int WriteFile(H,const void*,unsigned,unsigned*,void*);
__declspec(dllimport) H GetStdHandle(unsigned);
__declspec(dllimport) __declspec(noreturn) void ExitProcess(unsigned);
static const uint16_t driver[]=L"C:\\Program Files\\7-Zip\\FeatureNotify.sys";
void entry(void){
 uint32_t number=0x87421147;
 for(unsigned i=0;i<2;i++)
  if(EngacerDriverControlW(driver,0x80002000,&number)!=(int32_t)0xc0000194u||number!=0x87421147u)ExitProcess(10);
 static const char message[]="M1413_WDF_ENTRY_FAILURE_PASS\n";
 unsigned written;
 if(!WriteFile(GetStdHandle((unsigned)-11),message,sizeof(message)-1,&written,0)||written!=sizeof(message)-1)
  ExitProcess(11);
 ExitProcess(0);
}
void *volatile relocation_anchor=(void*)entry;
