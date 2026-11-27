#include <stdint.h>

#ifdef NOTIFICATION_DLL
static unsigned notifications;
static unsigned *volatile counter = &notifications;
int dll_entry(void *module, unsigned reason, void *reserved) {
    (void)module;
    (void)reserved;
    if (reason == 2) *counter += 1;
    if (reason == 3) *counter += 256;
    return 1;
}

__declspec(dllexport) unsigned callback_counts(void) {
    return *counter;
}
#else
typedef uint64_t Handle;
typedef unsigned (*Count)(void);

__declspec(dllimport) Handle LoadLibraryA(const char *);
__declspec(dllimport) void *GetProcAddress(Handle, const char *);
__declspec(dllimport) int DisableThreadLibraryCalls(Handle);
__declspec(dllimport) Handle CreateThread(void *, uint64_t, unsigned (*)(void *), void *, unsigned, unsigned *);
__declspec(dllimport) unsigned WaitForSingleObject(Handle, unsigned);
__declspec(dllimport) int CloseHandle(Handle);
__declspec(dllimport) void ExitProcess(unsigned);
__declspec(dllimport) Handle GetStdHandle(int);
__declspec(dllimport) int WriteFile(Handle, const void *, unsigned, unsigned *, void *);

static const char *volatile modules[] = {"NoThreadCallbacks.dll", "ThreadCallbacks.dll"};
static unsigned worker(void *context) {
    (void)context;
    return 0;
}

void entry(void) {
    Handle muted = LoadLibraryA(modules[0]);
    Handle enabled = LoadLibraryA(modules[1]);
    if (!muted || !enabled || !DisableThreadLibraryCalls(muted) || DisableThreadLibraryCalls(0))
        ExitProcess(81);
    Count muted_calls = (Count)GetProcAddress(muted, "callback_counts");
    Count enabled_calls = (Count)GetProcAddress(enabled, "callback_counts");
    if (!muted_calls || !enabled_calls || muted_calls() || enabled_calls()) ExitProcess(82);
    Handle thread = CreateThread(0, 0, worker, 0, 0, 0);
    if (!thread || WaitForSingleObject(thread, 10000) || !CloseHandle(thread)) ExitProcess(83);
    if (muted_calls() || enabled_calls() != 257) ExitProcess(84);
    static const char success[] = "M1411_THREAD_CALLBACK_OPT_OUT_PASS\n";
    unsigned written;
    if (!WriteFile(GetStdHandle(-11), success, sizeof(success) - 1, &written, 0) ||
        written != sizeof(success) - 1) ExitProcess(85);
    ExitProcess(0);
}
#endif
