#include <stdint.h>
#ifdef USB_PROPERTY_FIXTURE1413
#include <engine/windows8.h>
#include <engine/windows/raw_input1413.h>
#include <engine/windows/usb_interface1413.h>
__declspec(dllimport) unsigned GetRawInputDeviceList(raw1413_device *,unsigned *,unsigned);

static int64_t usb_session(unsigned operation,uint64_t token){
    register uint64_t fourth __asm__("r10") = 0;
    register uint64_t fifth __asm__("r8") = 0;
    uint64_t call=W8_SYS_USB_INTERFACE1413;
    __asm__ volatile("int $0x80" : "+a"(call)
                     : "D"((uint64_t)operation),"S"(token),"d"(UINT64_C(0)),
                       "r"(fourth),"r"(fifth) : "memory","rcx","r11");
    return (int64_t)call;
}
#endif

#ifndef WDM_BUFFERED_INPUT
#define WDM_BUFFERED_INPUT 20
#endif
#ifndef WDM_PENDING_INPUT
#define WDM_PENDING_INPUT 5
#endif
typedef uint64_t H;
__declspec(dllimport) int32_t EngacerDriverControlW(const uint16_t *,unsigned,uint32_t *);
__declspec(dllimport) int32_t EngacerDriverControlExW(const uint16_t *,unsigned,const void *,uint32_t,
                                                    void *,uint32_t,uint32_t *);
__declspec(dllimport) int WriteFile(H,const void *,unsigned,unsigned *,void *);
__declspec(dllimport) H GetStdHandle(unsigned);
__declspec(dllimport) void ExitProcess(unsigned);
__declspec(dllimport) H CreateThread(void *,uint64_t,unsigned (*)(void *),void *,unsigned,unsigned *);
__declspec(dllimport) int CancelSynchronousIo(H);
__declspec(dllimport) unsigned WaitForSingleObject(H,unsigned);
__declspec(dllimport) unsigned GetLastError(void);
__declspec(dllimport) int CloseHandle(H);
__declspec(dllimport) void Sleep(unsigned);
__declspec(dllimport) int SetConsoleCtrlHandler(int (*)(unsigned),int);
__declspec(dllimport) H GetModuleHandleW(const uint16_t *);
__declspec(dllimport) void *GetProcAddress(H,const char *);
__declspec(dllimport) unsigned GetCurrentThreadId(void);
static unsigned console_sender;
static unsigned console_trace;
static int console_last(unsigned event){
    if(event==1&&GetCurrentThreadId()!=console_sender)
        __atomic_store_n(&console_trace,11,__ATOMIC_RELEASE);
    return 0;
}
static int console_first(unsigned event){
    unsigned prior=__atomic_load_n(&console_trace,__ATOMIC_ACQUIRE);
    __atomic_store_n(&console_trace,event==1&&prior==11?12:19,__ATOMIC_RELEASE);
    return 1;
}
__declspec(dllimport) int GetConsoleMode(H,unsigned *);
__declspec(dllimport) int SetConsoleMode(H,unsigned);
__declspec(dllimport) int GetConsoleScreenBufferInfo(H,void *);
static void verify_console(void){
    H output=GetStdHandle((unsigned)-11);
    uint16_t screen[11];
    for(unsigned i=0;i<11;++i)screen[i]=0x5ba3;
    if(GetConsoleScreenBufferInfo(output,screen)||GetLastError()!=50||
       GetConsoleScreenBufferInfo(0,screen)||GetLastError()!=6)ExitProcess(101);
    for(unsigned i=0;i<11;++i)if(screen[i]!=0x5ba3)ExitProcess(102);
    unsigned mode=0,after=0;
    if(!GetConsoleMode(output,&mode)||!SetConsoleMode(output,mode)||
       SetConsoleMode(output,~mode)||GetLastError()!=50||
       !GetConsoleMode(output,&after)||after!=mode)ExitProcess(100);
    int (*generate)(unsigned,unsigned)=GetProcAddress(GetModuleHandleW(L"kernel32.dll"),"GenerateConsoleCtrlEvent");
    if(!generate)ExitProcess(97);
    console_sender=GetCurrentThreadId();
    if(!SetConsoleCtrlHandler(console_first,1)||!SetConsoleCtrlHandler(console_last,1)||
       generate(99,0)||GetLastError()!=87||generate(1,42)||GetLastError()!=50||
       !generate(1,0))ExitProcess(98);
    unsigned attempts=100;
    while(__atomic_load_n(&console_trace,__ATOMIC_ACQUIRE)!=12&&--attempts)Sleep(10);
    if(!attempts||!SetConsoleCtrlHandler(console_last,0)||
       SetConsoleCtrlHandler(console_last,0)||GetLastError()!=87||
       !SetConsoleCtrlHandler(console_first,0))ExitProcess(99);
}
static const uint16_t driver[]=L"C:\\Program Files\\7-Zip\\Driver1413.sys";
static unsigned issue_cancelable(void *arg){
    unsigned code=(unsigned)(uintptr_t)arg;
    uint64_t output=UINT64_C(0x8877665544332211);
    uint32_t input=5,written=99;
    int32_t status=EngacerDriverControlExW(driver,code,&input,sizeof(input),
                                           &output,4,&written);
    if(status!=(int32_t)0xc0000120u||output!=UINT64_C(0x8877665544332211)||written)ExitProcess(91);
    return 0;
}
static void verify_cancel(unsigned code){
    H worker=CreateThread(0,0,issue_cancelable,(void *)(uintptr_t)code,0,0);
    if(!worker)ExitProcess(93);
    unsigned attempts=100;
    while(!CancelSynchronousIo(worker)){
        if(GetLastError()!=1168||!--attempts)ExitProcess(94);
        Sleep(10);
    }
    if(WaitForSingleObject(worker,1000)||CancelSynchronousIo(worker)||GetLastError()!=1168||
       !CloseHandle(worker))ExitProcess(95);
}
#ifdef EVENT_STATE_FIXTURE1413
__declspec(dllimport) H CreateEventW(void *,int,int,const uint16_t *);
static void verify_event_state(void){
    int32_t (*set)(H,int32_t *)=GetProcAddress(GetModuleHandleW(L"ntdll.dll"),"NtSetEvent");
    H manual=CreateEventW(0,1,0,0),automatic=CreateEventW(0,0,0,0);
    int32_t previous=-1;
    if(!set||!manual||!automatic)ExitProcess(114);
    if(set(manual,(int32_t *)(uintptr_t)1)!=(int32_t)0xc0000005u||
       WaitForSingleObject(manual,0)!=258)ExitProcess(115);
    if(set(manual,&previous)||previous||WaitForSingleObject(manual,0)||
       set(manual,&previous)||previous!=1||WaitForSingleObject(manual,0))ExitProcess(116);
    if(set(automatic,0)||WaitForSingleObject(automatic,0)||
       WaitForSingleObject(automatic,0)!=258||set(automatic,&previous)||previous)ExitProcess(117);
    if(!CloseHandle(manual)||!CloseHandle(automatic)||
       set(manual,&previous)!=(int32_t)0xc0000008u)ExitProcess(118);
}
#endif
void entry(void);
void *volatile relocation1413=&entry;
static void emit_result(char *line,unsigned length,uint32_t value){
    static const char hex[]="0123456789abcdef";
    for(unsigned i=0;i<8;++i)
        line[length-2-i]=hex[(value>>(4*i))&15u];
    unsigned written;
    if(!WriteFile(GetStdHandle((unsigned)-11),line,length,&written,0)||
       written!=length)ExitProcess(83);
}
#ifdef COUNTER_FIXTURE1413
__declspec(dllimport) int QueryPerformanceFrequency(uint64_t *);
__declspec(dllimport) int QueryPerformanceCounter(uint64_t *);
#endif
void entry(void){
    verify_console();
#ifdef USB_PROPERTY_FIXTURE1413
    uint32_t rejected=WDM_BUFFERED_INPUT;
    if(EngacerDriverControlW(driver,0x80002000u,&rejected)!=(int32_t)0xc000003eu||
       rejected!=WDM_BUFFERED_INPUT)ExitProcess(144);
    raw1413_device devices[8];
    unsigned count=8;
    unsigned found=GetRawInputDeviceList(devices,&count,sizeof(*devices));
    if(!found||found>count||count>8)ExitProcess(145);
    int64_t usb=usb_session(W8_USB_INTERFACE_OPEN1413,devices[0].device);
    if(usb<=0)ExitProcess(146);
#ifdef USB_INTERFACE_PROPERTY_FIXTURE1413
#if USB_INTERFACE_REBOOT_PHASE == 2
    uint32_t saved=WDM_BUFFERED_INPUT^0x22158037u;
    if(EngacerDriverControlW(driver,0x80002044u,&saved)||saved!=(WDM_BUFFERED_INPUT^0x22158037u))
        ExitProcess(153);
    if(EngacerDriverControlW(driver,0x80002048u,&saved)||
       usb_session(W8_USB_INTERFACE_CLOSE1413,(uint64_t)usb))ExitProcess(154);
    static const char read_marker[]="M1413_WDM_INTERFACE_REBOOT_READ_PASS\n";
    unsigned read_written=0;
    if(!WriteFile(GetStdHandle((unsigned)-11),read_marker,sizeof(read_marker)-1,&read_written,0))
        ExitProcess(155);
    ExitProcess(0);
#endif
    for(unsigned code=0x80002040u;code<=0x80002048u;code+=4){
        uint32_t payload=WDM_BUFFERED_INPUT^0x87268135u;
        if(EngacerDriverControlW(driver,code,&payload)||payload!=(WDM_BUFFERED_INPUT^0x87268135u))
            ExitProcess(149+(code-0x80002040u)/4);
    }
#endif
#endif
#ifdef EVENT_STATE_FIXTURE1413
    verify_event_state();
#endif
#ifdef STATUS_FIXTURE1413
    unsigned (*translate)(uint32_t)=GetProcAddress(GetModuleHandleW(L"ntdll.dll"),"RtlNtStatusToDosError");
    if(!translate||translate(0xc0000010u)!=1)ExitProcess(103);
#endif
#ifdef COUNTER_FIXTURE1413
    uint64_t frequency=0,start=0,end=0;
    uint32_t driver_frequency=0;
    if(!QueryPerformanceFrequency(&frequency)||!QueryPerformanceCounter(&start)||
       EngacerDriverControlW(driver,0x8000202cu,&driver_frequency)||
       driver_frequency!=frequency||!QueryPerformanceCounter(&end)||end<=start)ExitProcess(121);
#endif
    uint32_t value=WDM_BUFFERED_INPUT;
    unsigned written=0;
    static const uint16_t unsupported[]=L"C:\\Program Files\\7-Zip\\DriverUnsupported1413.sys";
#ifdef MISSING_DRIVER_FIXTURE1413
    static const uint16_t missing[]=L"C:\\Program Files\\7-Zip\\DriverMissing1413.sys";
    if(EngacerDriverControlW(missing,0x80002000u,&value)!=(int32_t)0xc0000034u||
       value!=WDM_BUFFERED_INPUT)ExitProcess(105);
#endif
#ifdef BAD_PE_DRIVER_FIXTURE1413
    static const uint16_t *const malformed[]={
        L"C:\\Program Files\\7-Zip\\DriverBadSignature1413.sys",
        L"C:\\Program Files\\7-Zip\\DriverBadOffset1413.sys",
        L"C:\\Program Files\\7-Zip\\DriverShortHeader1413.sys",
#ifdef BAD_SECTION_DRIVER_FIXTURE1413
        L"C:\\Program Files\\7-Zip\\DriverWrongSubsystem1413.sys",
        L"C:\\Program Files\\7-Zip\\DriverWriteExecute1413.sys",
        L"C:\\Program Files\\7-Zip\\DriverBadSectionRange1413.sys",
#ifdef BAD_RELOCATION_DRIVER_FIXTURE1413
        L"C:\\Program Files\\7-Zip\\DriverBadRelocBlock1413.sys",
        L"C:\\Program Files\\7-Zip\\DriverBadRelocType1413.sys",
#endif
#endif
    };
    for(unsigned i=0;i<sizeof(malformed)/sizeof(*malformed);++i)
        if(EngacerDriverControlW(malformed[i],0x80002000u,&value)!=(int32_t)0xc000007bu||
           value!=WDM_BUFFERED_INPUT)ExitProcess(106+i);
#endif
    if(EngacerDriverControlW(unsupported,0x80002000u,&value)!=(int32_t)0xc0000139u||value!=WDM_BUFFERED_INPUT)
        ExitProcess(84);
    if(EngacerDriverControlW(driver,0x80002000u,&value)||value!=2u*WDM_BUFFERED_INPUT+1u)ExitProcess(81);
    if(EngacerDriverControlW(driver,0x80002004u,&value)!=(int32_t)0xc000000du||value!=2u*WDM_BUFFERED_INPUT+1u)
        ExitProcess(82);
    const uint16_t input=0x4241;
    uint64_t output=UINT64_C(0x8877665544332211);
    uint32_t completed=99;
    if(EngacerDriverControlExW(driver,0x80002008u,&input,sizeof(input),&output,sizeof(output),&completed)||
       completed!=2||output!=UINT64_C(0x8877665544335a59))ExitProcess(85);
    int32_t oversized=EngacerDriverControlExW(driver,0x8000200cu,0,0,&output,sizeof(output),&completed);
    if(oversized!=(int32_t)0xc000003eu||completed||output!=UINT64_C(0x8877665544335a59))ExitProcess(86);
#ifdef STATUS_FIXTURE1413
    if(translate(oversized)!=23)ExitProcess(104);
#endif
    if(EngacerDriverControlExW(driver,0x80002008u,&input,65537,&output,sizeof(output),&completed)!=(int32_t)0xc000000du)
        ExitProcess(87);
    completed=99;
    int32_t removed=EngacerDriverControlExW(driver,0x80002010u,0,0,0,0,&completed);
#ifdef STATUS_FIXTURE1413
    if(removed!=(int32_t)0xc0000056u||translate(removed)!=5||completed)
#else
    if(removed||completed)
#endif
        ExitProcess(88);
    for(unsigned code=0x80002024u;code<=0x80002028u;code+=4){
        uint32_t rejected_output=0xaabbccddu;
        completed=99;
        if(EngacerDriverControlExW(driver,code,&input,sizeof(input),
                                   &rejected_output,sizeof(rejected_output),&completed)!=(int32_t)0xc0000010u||
           rejected_output!=0xaabbccddu||completed)ExitProcess(code==0x80002024u?119:120);
    }
#ifdef DISPATCH_STATUS_FIXTURE1413
    for(unsigned code=0x80002030u;code<=0x80002034u;code+=4){
        uint32_t rejected_output=0xaabbccddu;
        completed=99;
        if(EngacerDriverControlExW(driver,code,&input,sizeof(input),
                                   &rejected_output,sizeof(rejected_output),&completed)!=(int32_t)0xc0000010u||
           rejected_output!=0xaabbccddu||completed)ExitProcess(code==0x80002030u?122:123);
    }
#endif
    value=WDM_PENDING_INPUT;
    if(EngacerDriverControlW(driver,0x80002014u,&value)||value!=WDM_PENDING_INPUT+37u)ExitProcess(89);
    char pending[]="M1413_WDM_PENDING_RESULT=00000000\n";
    emit_result(pending,sizeof(pending)-1,value);
    value=WDM_PENDING_INPUT;
    if(EngacerDriverControlW(driver,0x80002018u,&value)||value!=WDM_PENDING_INPUT+37u)ExitProcess(90);
    char draining[]="M1413_WDM_DRAINING_RESULT=00000000\n";
    emit_result(draining,sizeof(draining)-1,value);
    if(CancelSynchronousIo(0)||GetLastError()!=6)ExitProcess(92);
    verify_cancel(0x8000201cu);
    verify_cancel(0x80002020u);
    value=WDM_BUFFERED_INPUT;
    if(EngacerDriverControlW(driver,0x80002000u,&value)||value!=2u*WDM_BUFFERED_INPUT+1u)ExitProcess(96);
    char observation[]="M1413_WDM_BUFFERED_RESULT=00000000\n";
    emit_result(observation,sizeof(observation)-1,value);
    static const char message[]="M1413_WDM_DRIVER_CALLBACK_PASS\n";
    if(!WriteFile(GetStdHandle((unsigned)-11),message,sizeof(message)-1,&written,0))ExitProcess(83);
#ifdef USB_PROPERTY_FIXTURE1413
#if USB_INTERFACE_REBOOT_PHASE == 1
    uint32_t saved=WDM_BUFFERED_INPUT^0x22158037u;
    if(EngacerDriverControlW(driver,0x80002040u,&saved)||saved!=(WDM_BUFFERED_INPUT^0x22158037u))
        ExitProcess(156);
    static const char save_marker[]="M1413_WDM_INTERFACE_REBOOT_VALUE_SAVED\n";
    if(!WriteFile(GetStdHandle((unsigned)-11),save_marker,sizeof(save_marker)-1,&written,0))
        ExitProcess(157);
#endif
    if(usb_session(W8_USB_INTERFACE_CLOSE1413,(uint64_t)usb))ExitProcess(147);
    static const char property_message[]="M1413_WDM_USB_PROPERTY_PASS\n";
    if(!WriteFile(GetStdHandle((unsigned)-11),property_message,sizeof(property_message)-1,&written,0))ExitProcess(148);
#ifdef USB_INTERFACE_PROPERTY_FIXTURE1413
    static const char interface_message[]="M1413_WDM_INTERFACE_PROPERTY_PASS\n";
    if(!WriteFile(GetStdHandle((unsigned)-11),interface_message,sizeof(interface_message)-1,&written,0))ExitProcess(152);
#endif
#endif
    ExitProcess(0);
}
