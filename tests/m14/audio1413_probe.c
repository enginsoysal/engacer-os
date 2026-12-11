/* Native x64 caller for the M14.13 HDA stream lifetime probe. */
#include <stdint.h>

__declspec(dllimport) int PlaySoundW(const uint16_t *,uintptr_t,unsigned);
__declspec(dllimport) void Sleep(unsigned);
__declspec(dllimport) void ExitProcess(unsigned);
__declspec(dllimport) uint64_t GetStdHandle(unsigned);
__declspec(dllimport) int WriteFile(uint64_t,const void *,unsigned,unsigned *,void *);

__declspec(dllimport) const uint16_t *GetCommandLineW(void);
__declspec(dllimport) int CreateProcessW(const uint16_t *,uint16_t *,void *,void *,int,
                                        unsigned,void *,const uint16_t *,void *,void *);
__declspec(dllimport) unsigned WaitForSingleObject(uint64_t,unsigned);
__declspec(dllimport) int GetExitCodeProcess(uint64_t,unsigned *);
__declspec(dllimport) int CloseHandle(uint64_t);

__declspec(dllimport) unsigned GetLastError(void);
#ifdef AUDIO_STANDALONE1413
__declspec(dllimport) unsigned GetModuleFileNameW(uint64_t,uint16_t *,unsigned);
#endif

void entry(void);
void *volatile relocation1413=&entry;

void entry(void){
    enum { filename=0x20000, asynchronous=1, no_default=2 };
#ifdef AUDIO_STANDALONE1413
    uint16_t tone[260];
    unsigned length=GetModuleFileNameW(0,tone,260);
    if(!length||length>=260)ExitProcess(72);
    while(length&&tone[length-1]!='\\')--length;
    static const uint16_t sample[]=L"Audio1413.wav";
    if(!length||length+sizeof(sample)/sizeof(sample[0])>260)ExitProcess(72);
    for(unsigned i=0;i<sizeof(sample)/sizeof(sample[0]);++i)tone[length+i]=sample[i];
#ifdef AUDIO_EXPECT_BUSY1413
    if(!PlaySoundW(0,0,0))ExitProcess(76);
    if(PlaySoundW(tone,0,filename|asynchronous|no_default)||GetLastError()!=170)ExitProcess(77);
    static const char message[]="M1413_AUDIO_OTHER_APP_BUSY_PASS\n";
#else
    if(!PlaySoundW(tone,0,filename|asynchronous|no_default))ExitProcess(73);
    Sleep(1800);
    static const char message[]="M1413_AUDIO_CALLER_PASS\n";
#endif
#else
    const uint16_t *tone=L"C:\\Program Files\\7-Zip\\Audio1413.wav";
    const uint16_t *missing=L"C:\\Program Files\\7-Zip\\Missing1413.wav";
    unsigned flags=filename|asynchronous|no_default;
    const uint16_t *line=GetCommandLineW();
    unsigned length=0;
    while(line[length])++length;
    if(length&&line[length-1]=='!'){
        if(!PlaySoundW(0,0,0))ExitProcess(76);
        if(PlaySoundW(tone,0,flags))ExitProcess(77);
#ifdef CHECK_AUDIO_STATUS1413
        if(GetLastError()!=170)ExitProcess(81);
#endif
        ExitProcess(0);
    }
    if(PlaySoundW(tone,0,filename))ExitProcess(71);
    if(PlaySoundW(missing,0,flags))ExitProcess(72);
#ifdef CHECK_AUDIO_STATUS1413
    if(GetLastError()!=13)ExitProcess(82);
#endif
#ifdef AUDIO_NO_CONTROLLER1413
    for(unsigned attempt=0;attempt<2;++attempt)
        if(PlaySoundW(tone,0,flags)||GetLastError()!=1117)ExitProcess(83);
    static const char message[]="M1413_AUDIO_NO_CONTROLLER_PASS\n";
#else
    if(!PlaySoundW(tone,0,flags))ExitProcess(73);
    uint64_t startup[13]={104};
    struct {uint64_t process,thread;uint32_t pid,tid;} child={0};
    uint16_t command[]=L"\"C:\\Program Files\\7-Zip\\AudioChild1413.exe\" !";
    if(!CreateProcessW(0,command,0,0,0,0x08000000,0,0,startup,&child))ExitProcess(78);
    unsigned result=1;
    if(WaitForSingleObject(child.process,10000)||!GetExitCodeProcess(child.process,&result)||result)
        ExitProcess(79);
    if(!CloseHandle(child.thread)||!CloseHandle(child.process))ExitProcess(80);
    Sleep(1800);
    if(!PlaySoundW(tone,0,flags))ExitProcess(74);
    static const char message[]="M1413_AUDIO_CALLER_PASS\n";
#endif
#endif
    unsigned bytes=0;
    if(!WriteFile(GetStdHandle((unsigned)-11),message,sizeof(message)-1,&bytes,0)||
       bytes!=sizeof(message)-1)ExitProcess(75);
    ExitProcess(0);
}
