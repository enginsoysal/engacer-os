/* Native x64 caller for the M14.13 HDA stream lifetime probe. */
#include <stdint.h>

__declspec(dllimport) int PlaySoundW(const uint16_t *,uintptr_t,unsigned);
__declspec(dllimport) void Sleep(unsigned);
__declspec(dllimport) void ExitProcess(unsigned);
__declspec(dllimport) uint64_t GetStdHandle(unsigned);
__declspec(dllimport) int WriteFile(uint64_t,const void *,unsigned,unsigned *,void *);

void entry(void);
void *volatile relocation1413=&entry;

void entry(void){
    enum { filename=0x20000, asynchronous=1, no_default=2 };
    const uint16_t *tone=L"C:\\Program Files\\7-Zip\\Audio1413.wav";
    const uint16_t *missing=L"C:\\Program Files\\7-Zip\\Missing1413.wav";
    unsigned flags=filename|asynchronous|no_default;
    if(PlaySoundW(tone,0,filename))ExitProcess(71);
    if(PlaySoundW(missing,0,flags))ExitProcess(72);
    if(!PlaySoundW(tone,0,flags))ExitProcess(73);
    Sleep(1800);
    if(!PlaySoundW(tone,0,flags))ExitProcess(74);
    static const char message[]="M1413_AUDIO_CALLER_PASS\n";
    unsigned bytes=0;
    if(!WriteFile(GetStdHandle((unsigned)-11),message,sizeof(message)-1,&bytes,0)||
       bytes!=sizeof(message)-1)ExitProcess(75);
    ExitProcess(0);
}
