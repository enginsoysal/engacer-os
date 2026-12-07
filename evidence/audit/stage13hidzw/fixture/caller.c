#include <stdint.h>
typedef uint64_t H;
__declspec(dllimport) int32_t EngacerDriverControlExW(const uint16_t*,unsigned,const void*,uint32_t,void*,uint32_t,uint32_t*);
__declspec(dllimport) int WriteFile(H,const void*,unsigned,unsigned*,void*);
__declspec(dllimport) H GetStdHandle(unsigned);
__declspec(dllimport) __declspec(noreturn) void ExitProcess(unsigned);
__declspec(dllimport) int RegCreateKeyExW(H,const uint16_t*,unsigned,void*,unsigned,unsigned,void*,H*,unsigned*);
__declspec(dllimport) int RegSetValueExW(H,const uint16_t*,unsigned,unsigned,const void*,unsigned);
__declspec(dllimport) int RegQueryValueExW(H,const uint16_t*,unsigned*,unsigned*,void*,unsigned*);
__declspec(dllimport) int RegCloseKey(H);
void entry(void){
 H key=0; unsigned disposition=0;
 if(RegCreateKeyExW(0x80000001u,L"Software\\Engacer\\NTRegistry\\Machine\\Software\\EngacerFixture",0,0,0,3,0,&key,&disposition))ExitProcess(10);
 uint32_t value=0xf295b1a3u;
 if(RegSetValueExW(key,L"Probe",0,4,&value,4))ExitProcess(11);
 uint32_t used=0;
 int32_t status=EngacerDriverControlExW(L"C:\\Program Files\\7-Zip\\fixture.sys",0x80002000,0,0,0,0,&used);
 unsigned size=4,type=0;
 if(!status&&(used||RegQueryValueExW(key,L"Probe",0,&type,&value,&size)||type!=4||size!=4||value!=0x7d12ac4eu))status=(int32_t)0xc000003eu;
 if(RegCloseKey(key))ExitProcess(12);
 char line[]="WDM_DEVICE_TEST_STATU=00000000\n";
 static const char digits[]="0123456789abcdef";
 for(unsigned i=0;i<8;i++)line[22+i]=digits[((uint32_t)status>>(28-4*i))&15];
 unsigned written;
 if(!WriteFile(GetStdHandle((unsigned)-11),line,sizeof(line)-1,&written,0))ExitProcess(14);
 ExitProcess(status!=0);
}
void *volatile relocation_anchor=(void*)entry;
