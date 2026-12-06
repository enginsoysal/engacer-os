#include <stdint.h>
typedef void *handle;
typedef struct {
    uint8_t before_size[68];
    uint16_t size, driver_extra;
    uint32_t fields;
    uint8_t before_display[92];
    uint32_t bpp,width,height,flags,frequency;
    uint8_t tail[32];
} mode;
_Static_assert(sizeof(mode)==220,"DEVMODEW layout");
__declspec(dllimport) int EnumDisplaySettingsW(const uint16_t *,unsigned,mode *);
__declspec(dllimport) handle GetStdHandle(unsigned);
__declspec(dllimport) int WriteFile(handle,const void *,unsigned,unsigned *,void *);
__declspec(dllimport) void ExitProcess(unsigned);
void entry(void);
void *volatile relocation=&entry;
static void print(const char *text,unsigned size){
    unsigned wrote=0;
    if(!WriteFile(GetStdHandle((unsigned)-11),text,size,&wrote,0)||wrote!=size)ExitProcess(84);
}
static void number(char *out,unsigned value){
    for(unsigned i=0;i<5;++i){out[4-i]=(char)('0'+value%10);value/=10;}
}
void entry(void){
    mode display={.size=sizeof(display)};
    if(!EnumDisplaySettingsW(0,UINT32_MAX,&display))ExitProcess(81);
    if((display.fields&0x1c0000)!=0x1c0000||!display.width||!display.height||display.bpp<32)
        ExitProcess(82);
    char text[]="M14_DISPLAY_MODE_PASS 00000x00000x00000\n";
    number(text+22,display.width);
    number(text+28,display.height);
    number(text+34,display.bpp);
    print(text,sizeof(text)-1);
    ExitProcess(0);
}
