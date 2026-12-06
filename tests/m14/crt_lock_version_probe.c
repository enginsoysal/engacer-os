/* Exercise real CRT lock ownership and both Win32 version structure layouts. */
typedef unsigned long long HANDLE;
typedef unsigned short WCHAR;
typedef struct {
    unsigned size, major, minor, build, platform;
    char service[128];
    unsigned short service_major, service_minor, suite;
    unsigned char product, reserved;
} version_a;
typedef struct {
    unsigned size, major, minor, build, platform;
    WCHAR service[128];
    unsigned short service_major, service_minor, suite;
    unsigned char product, reserved;
} version_w;
_Static_assert(sizeof(version_a) == 156 && sizeof(version_w) == 284, "Win32 layouts");

__declspec(dllimport) void _lock(unsigned);
__declspec(dllimport) void _unlock(unsigned);
__declspec(dllimport) int GetVersionExA(version_a *);
__declspec(dllimport) int GetVersionExW(version_w *);
__declspec(dllimport) HANDLE CreateEventW(void *, int, int, const WCHAR *);
__declspec(dllimport) int SetEvent(HANDLE);
__declspec(dllimport) HANDLE CreateThread(void *, HANDLE, unsigned (*)(void *),
                                         void *, unsigned, unsigned *);
__declspec(dllimport) unsigned WaitForSingleObject(HANDLE, unsigned);
__declspec(dllimport) int GetExitCodeThread(HANDLE, unsigned *);
__declspec(dllimport) int CloseHandle(HANDLE);
__declspec(dllimport) HANDLE GetStdHandle(unsigned);
__declspec(dllimport) int WriteFile(HANDLE, const void *, unsigned, unsigned *, void *);
__declspec(dllimport) void ExitProcess(unsigned);

static const char message[] = "M14_CRT_LOCK_VERSION_PASS\n";
static const char *volatile output = message;
static version_a ansi;
static version_w wide;

static void check(int condition, unsigned failure)
{
    if (!condition)
        ExitProcess(failure);
}

static unsigned worker(void *context)
{
    _lock(9);
    _unlock(9);
    if (!SetEvent((HANDLE)context))
        return 18;
    _lock(7);
    _unlock(7);
    return 17;
}

void entry(void)
{
    ansi.size = sizeof(ansi);
    wide.size = sizeof(wide);
    check(GetVersionExA(&ansi) && GetVersionExW(&wide)
          && ansi.size == sizeof(ansi) && wide.size == sizeof(wide), 1);
    check(ansi.major && ansi.major == wide.major && ansi.minor == wide.minor
          && ansi.build == wide.build && ansi.platform == wide.platform
          && ansi.product == wide.product && ansi.service_major == wide.service_major
          && ansi.service_minor == wide.service_minor && ansi.suite == wide.suite, 2);
    ansi.size = 148;
    ansi.product = 0x7e;
    check(GetVersionExA(&ansi) && ansi.size == 148 && ansi.product == 0x7e, 3);
    ansi.size = 149;
    check(!GetVersionExA(&ansi) && ansi.size == 149 && ansi.product == 0x7e, 4);

    HANDLE entered = CreateEventW(0, 1, 0, 0);
    check(entered != 0, 5);
    _lock(7);
    _lock(7);
    HANDLE thread = CreateThread(0, 0, worker, (void *)entered, 0, 0);
    check(thread && WaitForSingleObject(entered, 5000) == 0, 6);
    check(WaitForSingleObject(thread, 100) == 258, 7);
    _unlock(7);
    check(WaitForSingleObject(thread, 100) == 258, 8);
    _unlock(7);
    unsigned result = 0;
    check(WaitForSingleObject(thread, 5000) == 0
          && GetExitCodeThread(thread, &result) && result == 17, 9);
    check(CloseHandle(thread) && CloseHandle(entered), 10);
    unsigned written = 0;
    check(WriteFile(GetStdHandle((unsigned)-11), output, sizeof(message) - 1, &written, 0)
          && written == sizeof(message) - 1, 11);
    ExitProcess(0);
}
