#include <stdint.h>

typedef uint64_t H;
__declspec(dllimport) H LoadLibraryW(const uint16_t *);
__declspec(dllimport) void *GetProcAddress(H, const char *);
__declspec(dllimport) int FreeLibrary(H);
__declspec(dllimport) H GetStdHandle(unsigned);
__declspec(dllimport) int WriteFile(H, const void *, unsigned, unsigned *, void *);
__declspec(dllimport) void ExitProcess(unsigned);

void entry(void) {
    H module = LoadLibraryW(L"7z.dll");
    if (!module) ExitProcess(72);
    int (*formats)(unsigned *) = (int (*)(unsigned *))GetProcAddress(module, "GetNumberOfFormats");
    if (!formats) ExitProcess(73);
    unsigned count = 0;
    if (formats(&count) || !count || !FreeLibrary(module)) ExitProcess(74);
    static const char message[] = "M261209_7ZIP_FORMATS_VERIFIED\n";
    unsigned written = 0;
    if (!WriteFile(GetStdHandle((unsigned)-11), message, sizeof(message) - 1, &written, 0)
        || written != sizeof(message) - 1) ExitProcess(75);
    ExitProcess(0);
}
