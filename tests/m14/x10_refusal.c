/* A missing static OS API must never return success. A runtime lookup of
 * the same name must report absence rather than exposing the refusal code. */
#include <stdint.h>
#define API __declspec(dllimport)
API void *GetProcAddress(uint64_t,const char*);
API uint64_t GetModuleHandleW(const uint16_t*);
API __declspec(noreturn) void ExitProcess(unsigned);
API void UnavailableProbeOperation(void);
void entry(void){
 uint64_t module=GetModuleHandleW(u"kernel32.dll");
 if(!module||GetProcAddress(module,"UnavailableProbeOperation"))ExitProcess(33);
 UnavailableProbeOperation();
 ExitProcess(0);
}
