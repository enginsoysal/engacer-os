#include <stdint.h>
#include <engine/windows8.h>
#include <engine/windows/usb_interface1413.h>
typedef uint64_t H;
__declspec(dllimport) int32_t EngacerDriverControlExW(const uint16_t*,unsigned,const void*,uint32_t,void*,uint32_t,uint32_t*);
__declspec(dllimport) int WriteFile(H,const void*,unsigned,unsigned*,void*);
__declspec(dllimport) H GetStdHandle(unsigned);
__declspec(dllimport) __declspec(noreturn) void ExitProcess(unsigned);
__declspec(dllimport) unsigned EventActivityIdControl(unsigned,void*);
void entry(void){
 uint64_t original[2]={UINT64_C(0xb710519023adc7ef),UINT64_C(0x697f82e509fba1dc)},observed[2],returned[2];
 uint32_t used=0;
 if(EventActivityIdControl(2,original))ExitProcess(15);
 int32_t status=EngacerDriverControlExW(L"C:\\Program Files\\7-Zip\\fixture.sys",0x80002000,original,16,returned,16,&used);
 if(!status&&(used!=16||EventActivityIdControl(1,observed)||
    observed[0]!=returned[0]||observed[1]!=returned[1]))status=(int32_t)0xc000003eu;
 char line[]="WDM_DEVICE_TEST_STATU=00000000\n";
 static const char digits[]="0123456789abcdef";
 for(unsigned i=0;i<8;i++)line[22+i]=digits[((uint32_t)status>>(28-4*i))&15];
 unsigned written;
 if(!WriteFile(GetStdHandle((unsigned)-11),line,sizeof(line)-1,&written,0))ExitProcess(14);
 ExitProcess(0);
}
void *volatile relocation_anchor=(void*)entry;
