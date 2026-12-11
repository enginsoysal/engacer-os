/* Exercise the exact legacy MSVCRT exports used by original applications. */
typedef unsigned long long SIZE;
typedef unsigned long long HANDLE;

__declspec(dllimport) int memcpy_s(void *, SIZE, const void *, SIZE);
__declspec(dllimport) int memmove_s(void *, SIZE, const void *, SIZE);
__declspec(dllimport) int *_errno(void);
__declspec(dllimport) HANDLE CreateThread(void *, SIZE, unsigned (*)(void *),
                                         void *, unsigned, unsigned *);
__declspec(dllimport) unsigned WaitForSingleObject(HANDLE, unsigned);
__declspec(dllimport) int GetExitCodeThread(HANDLE, unsigned *);
__declspec(dllimport) int CloseHandle(HANDLE);
__declspec(dllimport) HANDLE GetStdHandle(unsigned);
__declspec(dllimport) int WriteFile(HANDLE, const void *, unsigned, unsigned *, void *);
__declspec(dllimport) void ExitProcess(unsigned);

static const char message[] = "M14_CRT_MEMORY_PASS\n";
static const char *volatile output = message;

static void check(int condition, unsigned failure)
{
    if (!condition)
        ExitProcess(failure);
}

static unsigned child(void *context)
{
    (void)context;
    return memmove_s(0, 0, "x", 1) == 22 && *_errno() == 22 ? 17 : 18;
}

void entry(void)
{
    unsigned random = 0xe9b83a21u;
    unsigned char source[64], dest[64];
    *_errno() = 123;
    for (unsigned round = 0; round < 64; ++round) {
        unsigned count = round + 1;
        for (unsigned i = 0; i < sizeof(source); ++i) {
            random = random * 1664525u + 1013904223u;
            source[i] = (unsigned char)(random >> 24);
            dest[i] = 0x5a;
        }
        check(memcpy_s(dest, sizeof(dest), source, count) == 0, 1);
        for (unsigned i = 0; i < sizeof(dest); ++i)
            check(dest[i] == (i < count ? source[i] : 0x5a), 2);
        check(memcpy_s(dest, sizeof(dest), source, sizeof(source)) == 0, 3);
        unsigned shift = round % 31 + 1;
        check(memmove_s(dest + shift, sizeof(dest) - shift, dest, sizeof(dest) - shift) == 0, 4);
        for (unsigned i = 0; i < sizeof(dest); ++i)
            check(dest[i] == source[i < shift ? i : i - shift], 5);
        check(memmove_s(dest, sizeof(dest), dest + shift, sizeof(dest) - shift) == 0, 6);
        for (unsigned i = 0; i < sizeof(dest) - shift; ++i)
            check(dest[i] == source[i], 7);
    }
    check(memcpy_s(0, 0, 0, 0) == 0 && memmove_s(0, 0, 0, 0) == 0
          && *_errno() == 123, 8);

    dest[0] = 17;
    dest[1] = 19;
    check(memmove_s(dest, 1, source, 2) == 34 && *_errno() == 34
          && dest[0] == 17 && dest[1] == 19, 9);
    check(memcpy_s(dest, 1, source, 2) == 34 && *_errno() == 34
          && dest[0] == 0 && dest[1] == 19, 10);
    dest[0] = 23;
    check(memmove_s(dest, 1, 0, 1) == 22 && *_errno() == 22 && dest[0] == 23, 11);
    check(memcpy_s(dest, 1, 0, 1) == 22 && *_errno() == 22
          && dest[0] == 0 && dest[1] == 19, 12);

    *_errno() = 123;
    HANDLE thread = CreateThread(0, 0, child, 0, 0, 0);
    unsigned code = 0;
    check(thread && WaitForSingleObject(thread, 5000) == 0
          && GetExitCodeThread(thread, &code) && code == 17
          && CloseHandle(thread) && *_errno() == 123, 13);
    unsigned written = 0;
    check(WriteFile(GetStdHandle((unsigned)-11), output, sizeof(message) - 1, &written, 0)
          && written == sizeof(message) - 1, 14);
    ExitProcess(0);
}
