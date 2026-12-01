#include <stdint.h>

__declspec(dllimport) uint64_t GetStdHandle(unsigned);
__declspec(dllimport) int WriteFile(uint64_t,const void*,unsigned,unsigned*,void*);
__declspec(dllimport) void ExitProcess(unsigned);

#ifndef APPX_PROBE_MESSAGE
#define APPX_PROBE_MESSAGE "M1412_MSIX_PRIVATE_DESKTOP_PASS"
#endif
static const char message[] = APPX_PROBE_MESSAGE "\n";
static const char *volatile relocated_message = message;

void entry(void) {
    unsigned written = 0;
    int success = WriteFile(GetStdHandle((unsigned)-11), relocated_message, sizeof(message) - 1, &written, 0);
    ExitProcess(success && written == sizeof(message) - 1 ? 0 : 1);
}
