#include <stdint.h>

typedef uint64_t H;
typedef uint16_t W;
__declspec(dllimport) H LoadLibraryW(const W *);
__declspec(dllimport) void *GetProcAddress(H, const char *);
__declspec(dllimport) int FreeLibrary(H);
__declspec(dllimport) unsigned GetModuleFileNameW(H, W *, unsigned);
__declspec(dllimport) unsigned GetLastError(void);
__declspec(dllimport) H GetStdHandle(unsigned);
__declspec(dllimport) int WriteFile(H, const void *, unsigned, unsigned *, void *);
__declspec(dllimport) void ExitProcess(unsigned);

static void require(int condition, unsigned code) {
    if (!condition) ExitProcess(code);
}

void entry(void) {
    H module = LoadLibraryW(L"revision-dll.dll");
#ifdef EXPECT_MISSING
    require(!module && GetLastError() == 126, 61);
    const char message[] = "M261205_MISSING_126\n";
#else
    require(module != 0, 62);
    H same = LoadLibraryW(L"revision-dll.dll");
    require(same == module, 63);
    static const W path[] = L"C:\\Windows\\System32\\revision-dll.dll";
    W actual[260];
    unsigned chars = GetModuleFileNameW(module, actual, 260);
    require(chars + 1 == sizeof(path) / sizeof(*path), 64);
    for (unsigned i = 0; i <= chars; ++i) require(actual[i] == path[i], 65);
    unsigned (*identity)(void) = (unsigned (*)(void))GetProcAddress(module, "BundleIdentity");
    require(identity && identity() == EXPECT_VALUE, 66);
    require(FreeLibrary(same) && identity() == EXPECT_VALUE, 67);
    require(FreeLibrary(module), 68);
    const char message[] = "M261205_DLL_PATH_CACHE_EXPORT_VERIFIED\n";
#endif
    unsigned bytes;
    require(WriteFile(GetStdHandle((unsigned)-11), message, sizeof(message) - 1, &bytes, 0)
            && bytes == sizeof(message) - 1, 69);
    ExitProcess(0);
}
