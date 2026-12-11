#include <stdint.h>
#include <engine/windows8.h>
typedef uint64_t H;
__declspec(dllimport) int32_t EngacerDriverControlExW(const uint16_t*,unsigned,const void*,uint32_t,void*,uint32_t,uint32_t*);
__declspec(dllimport) int WriteFile(H,const void*,unsigned,unsigned*,void*);
__declspec(dllimport) H GetStdHandle(unsigned);
__declspec(dllimport) __declspec(noreturn) void ExitProcess(unsigned);
void entry(void){
 static const uint16_t path[]=L"C:\\Program Files\\7-Zip\\usbaudio2.sys";
 const uint32_t input=0x13572468u;uint32_t output=0xccccccccu,used=0;
 int32_t status=EngacerDriverControlExW(path,0x80002000u,&input,sizeof(input),&output,sizeof(output),&used);
 char line[]="USBAUDIO2_CONTROL_STATUS=00000000 USED=00000000 OUTPUT=00000000\n";
 static const char digits[]="0123456789abcdef";
 for(unsigned i=0;i<8;i++)line[sizeof("USBAUDIO2_CONTROL_STATUS=")-1+i]=digits[((uint32_t)status>>(28-4*i))&15];
 unsigned at=sizeof("USBAUDIO2_CONTROL_STATUS=00000000 USED=")-1;
 for(unsigned i=0;i<8;i++)line[at+i]=digits[(used>>(28-4*i))&15];
 at=sizeof("USBAUDIO2_CONTROL_STATUS=00000000 USED=00000000 OUTPUT=")-1;
 for(unsigned i=0;i<8;i++)line[at+i]=digits[(output>>(28-4*i))&15];
 unsigned written;H stream=GetStdHandle((unsigned)-11);
 if(!WriteFile(stream,line,sizeof(line)-1,&written,0)||written!=sizeof(line)-1)ExitProcess(14);
 ExitProcess(0);
}
void *volatile relocation_anchor=(void*)entry;
