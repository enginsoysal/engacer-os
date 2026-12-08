#include <engine/windows/wdm1413.h>
__declspec(dllimport) unsigned DbgPrintEx(unsigned,unsigned,const char *,...);

static unsigned ready,calls;

__declspec(dllexport) uint32_t TransformRequest(uint32_t input){
    if(!ready)return 0;
    ++calls;
    return (input<<9|input>>23)^0x4ab931ecu;
}

__declspec(dllexport) uint32_t TransformOtherRequest(uint32_t input){
    return TransformRequest(~input);
}

__declspec(dllexport) int32_t DllInitialize(wdm1413_unicode_string *registry){
    const uint16_t *path=(const void *)(uintptr_t)registry->buffer;
    unsigned chars=registry->length/2;
    static const uint16_t suffix[]=u"\\helper";
    if(chars<7||!path||ready)return (int32_t)0xc000000du;
    for(unsigned i=0;i<7;++i)if(path[chars-7+i]!=suffix[i])return (int32_t)0xc000000du;
    ready=1;
    return 0;
}

__declspec(dllexport) int32_t DllUnload(void){
    DbgPrintEx(0,0,"EXPORT_UNLOAD %u\n",calls);
    if(!ready||calls!=2)return (int32_t)0xc000000du;
    ready=0;
    return 0;
}

int32_t DriverEntry(void){return (int32_t)0xc0000001u;}
void *volatile relocation_anchor=(void *)DriverEntry;
