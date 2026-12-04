#include <stdint.h>
typedef uint64_t H;
__declspec(dllimport) int32_t EngacerDriverControlW(const uint16_t *,unsigned,uint32_t *);
__declspec(dllimport) int32_t EngacerDriverControlExW(const uint16_t *,unsigned,const void *,uint32_t,
                                                    void *,uint32_t,uint32_t *);
__declspec(dllimport) int WriteFile(H,const void *,unsigned,unsigned *,void *);
__declspec(dllimport) H GetStdHandle(unsigned);
__declspec(dllimport) void ExitProcess(unsigned);
void entry(void);
void *volatile relocation1413=&entry;
void entry(void){
    static const uint16_t driver[]=L"C:\\Program Files\\7-Zip\\Driver1413.sys";
    uint32_t value=20;
    unsigned written=0;
    static const uint16_t unsupported[]=L"C:\\Program Files\\7-Zip\\DriverUnsupported1413.sys";
    if(EngacerDriverControlW(unsupported,0x80002000u,&value)!=(int32_t)0xc0000139u||value!=20)
        ExitProcess(84);
    if(EngacerDriverControlW(driver,0x80002000u,&value)||value!=41)ExitProcess(81);
    if(EngacerDriverControlW(driver,0x80002004u,&value)!=(int32_t)0xc000000du||value!=41)
        ExitProcess(82);
    const uint16_t input=0x4241;
    uint64_t output=UINT64_C(0x8877665544332211);
    uint32_t completed=99;
    if(EngacerDriverControlExW(driver,0x80002008u,&input,sizeof(input),&output,sizeof(output),&completed)||
       completed!=2||output!=UINT64_C(0x8877665544335a59))ExitProcess(85);
    if(EngacerDriverControlExW(driver,0x8000200cu,0,0,&output,sizeof(output),&completed)!=(int32_t)0xc000003eu||
       completed||output!=UINT64_C(0x8877665544335a59))ExitProcess(86);
    if(EngacerDriverControlExW(driver,0x80002008u,&input,65537,&output,sizeof(output),&completed)!=(int32_t)0xc000000du)
        ExitProcess(87);
    completed=99;
    if(EngacerDriverControlExW(driver,0x80002010u,0,0,0,0,&completed)||completed)
        ExitProcess(88);
    value=5;
    if(EngacerDriverControlW(driver,0x80002014u,&value)||value!=42)ExitProcess(89);
    value=5;
    if(EngacerDriverControlW(driver,0x80002018u,&value)||value!=42)ExitProcess(90);
    static const char message[]="M1413_WDM_DRIVER_CALLBACK_PASS\n";
    if(!WriteFile(GetStdHandle((unsigned)-11),message,sizeof(message)-1,&written,0))ExitProcess(83);
    ExitProcess(0);
}
