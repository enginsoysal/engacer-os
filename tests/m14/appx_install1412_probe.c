#include <stdint.h>

__declspec(dllimport) uint64_t GetStdHandle(unsigned);
__declspec(dllimport) int WriteFile(uint64_t,const void*,unsigned,unsigned*,void*);
__declspec(dllimport) void ExitProcess(unsigned);

static const char message[] = "M1412_MSIX_PRIVATE_DESKTOP_PASS\n";
static const char *volatile relocated_message = message;

void entry(void) {
    unsigned written = 0;
    int success = WriteFile(GetStdHandle((unsigned)-11), relocated_message, sizeof(message) - 1, &written, 0);
    ExitProcess(success && written == sizeof(message) - 1 ? 0 : 1);
}
