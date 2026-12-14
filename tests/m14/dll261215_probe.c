#include <stdint.h>

typedef uint64_t H;
typedef uint16_t W;
__declspec(dllimport) H LoadLibraryW(const W *);
__declspec(dllimport) H GetModuleHandleW(const W *);
__declspec(dllimport) void *GetProcAddress(H, const char *);
__declspec(dllimport) unsigned GetModuleFileNameW(H, W *, unsigned);
__declspec(dllimport) H GetStdHandle(unsigned);
__declspec(dllimport) int WriteFile(H, const void *, unsigned, unsigned *, void *);
__declspec(dllimport) __declspec(noreturn) void ExitProcess(unsigned);

static void require(int condition, unsigned code) {
    if (!condition) ExitProcess(code);
}

static void require_path(H module, const W *path) {
    W actual[128];
    unsigned count = GetModuleFileNameW(module, actual, 128);
    unsigned i = 0;
    require(count && count < 128, 64);
    while (path[i]) {
        require(i < count && path[i] == actual[i], 65);
        ++i;
    }
    require(i == count && !actual[i], 65);
}

void entry(void) {
    H bridge = LoadLibraryW(L"revision-bridge.dll");
    require(bridge != 0, 62);
    H leaf = GetModuleHandleW(L"revision-leaf.dll");
    require(leaf != 0, 63);
    require_path(bridge, L"C:\\Windows\\System32\\revision-bridge.dll");
    require_path(leaf, L"C:\\Windows\\System32\\revision-leaf.dll");
    unsigned (*identity)(void) = (unsigned (*)(void))GetProcAddress(bridge, "ChainIdentity");
    require(identity && identity() == EXPECT_VALUE, 66);
    const char message[] = "M261215_TRANSITIVE_VALUE_AND_PATHS_VERIFIED\n";
    unsigned bytes;
    require(WriteFile(GetStdHandle((unsigned)-11), message, sizeof(message) - 1, &bytes, 0)
            && bytes == sizeof(message) - 1, 69);
    ExitProcess(0);
}
