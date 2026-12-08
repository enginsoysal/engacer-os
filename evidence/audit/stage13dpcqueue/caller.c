#include <stdint.h>
#include <engine/windows8.h>
#include <engine/windows/usb_interface1413.h>
typedef uint64_t H;
__declspec(dllimport) int32_t EngacerDriverControlExW(const uint16_t*,unsigned,const void*,uint32_t,void*,uint32_t,uint32_t*);
__declspec(dllimport) int WriteFile(H,const void*,unsigned,unsigned*,void*);
__declspec(dllimport) H GetStdHandle(unsigned);
__declspec(dllimport) __declspec(noreturn) void ExitProcess(unsigned);
void entry(void){
 uint32_t data=0xf44523deu,used=0;
 int32_t status=EngacerDriverControlExW(L"C:\\Program Files\\7-Zip\\fixture.sys",0x80002000,&data,4,&data,4,&used);
 if(!status&&(used!=4||data!=(0xf44523deu^0x5aa5fe23u)))status=(int32_t)0xc000003eu;
 char line[]="WDM_DPC_QUEUE_STATUS=00000000\n";
 static const char digits[]="0123456789abcdef";
 unsigned start=sizeof("WDM_DPC_QUEUE_STATUS=")-1;
 for(unsigned i=0;i<8;i++)line[start+i]=digits[((uint32_t)status>>(28-4*i))&15];
 unsigned written;
 if(!WriteFile(GetStdHandle((unsigned)-11),line,sizeof(line)-1,&written,0))ExitProcess(14);
 ExitProcess(0);
}
void *volatile relocation_anchor=(void*)entry;
