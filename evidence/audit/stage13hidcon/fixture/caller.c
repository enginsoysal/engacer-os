#include <stdint.h>
#include <engine/windows8.h>
#include <engine/windows/usb_interface1413.h>
typedef uint64_t H;
__declspec(dllimport) unsigned GetCurrentProcessId(void);
__declspec(dllimport) int ProcessIdToSessionId(unsigned,unsigned*);
__declspec(dllimport) int32_t EngacerDriverControlExW(const uint16_t*,unsigned,const void*,uint32_t,void*,uint32_t,uint32_t*);
__declspec(dllimport) int WriteFile(H,const void*,unsigned,unsigned*,void*);
__declspec(dllimport) H GetStdHandle(unsigned);
__declspec(dllimport) __declspec(noreturn) void ExitProcess(unsigned);
void entry(void){
 uint32_t data=0xf44523deu,used=0;
 int32_t status=EngacerDriverControlExW(L"C:\\Program Files\\7-Zip\\fixture.sys",0x80002000,&data,4,&data,4,&used);
 unsigned session=0;
 if(!status&&(used!=4||!ProcessIdToSessionId(GetCurrentProcessId(),&session)||data!=session))status=(int32_t)0xc000003eu;
 char line[]="WDM_DEVICE_TEST_STATU=00000000\n";
 static const char digits[]="0123456789abcdef";
 for(unsigned i=0;i<8;i++)line[22+i]=digits[((uint32_t)status>>(28-4*i))&15];
 unsigned written;
 if(!WriteFile(GetStdHandle((unsigned)-11),line,sizeof(line)-1,&written,0))ExitProcess(14);
 ExitProcess(0);
}
void *volatile relocation_anchor=(void*)entry;
