#include <stdint.h>

typedef uint64_t Handle;
__declspec(dllimport) Handle LoadLibraryA(const char *);
__declspec(dllimport) unsigned GetLastError(void);
__declspec(dllimport) void ExitProcess(unsigned);
__declspec(dllimport) Handle GetStdHandle(int);
__declspec(dllimport) int WriteFile(Handle, const void *, unsigned, unsigned *, void *);

#ifndef TRACE_FRAMEWORK
static const char *volatile paths[] = {
    "Managed.dll",
    "C:\\Program Files\\7-Zip\\Managed.dll",
    "AbsentManagedProbe.dll"
};

void entry(void) {
    if (LoadLibraryA(paths[0]) || GetLastError() != 50) ExitProcess(91);
    if (LoadLibraryA(paths[1]) || GetLastError() != 50) ExitProcess(92);
    if (LoadLibraryA(paths[2]) || GetLastError() != 126) ExitProcess(93);
    static const char result[] = "M1411_OPTIONAL_CLR_PROBE_CONTINUED\n";
    unsigned written;
    if (!WriteFile(GetStdHandle(-11), result, sizeof(result) - 1, &written, 0) ||
        written != sizeof(result) - 1) ExitProcess(94);
    ExitProcess(0);
}
#else
static const char *volatile shim = "mscoree.dll";

void entry(void) {
    ExitProcess(LoadLibraryA(shim) ? 0 : GetLastError());
}
#endif
