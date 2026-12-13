#include <stdint.h>

typedef uint64_t H;
typedef uint16_t W;
__declspec(dllimport) H LoadLibraryW(const W *);
__declspec(dllimport) void *GetProcAddress(H, const char *);
__declspec(dllimport) int FreeLibrary(H);
__declspec(dllimport) int RegCreateKeyExW(H, const W *, unsigned, W *, unsigned, unsigned, void *, H *, unsigned *);
__declspec(dllimport) int RegOpenKeyExW(H, const W *, unsigned, unsigned, H *);
__declspec(dllimport) int RegSetValueExW(H, const W *, unsigned, unsigned, const void *, unsigned);
__declspec(dllimport) int RegQueryValueExW(H, const W *, unsigned *, unsigned *, void *, unsigned *);
__declspec(dllimport) int RegCloseKey(H);
__declspec(dllimport) H GetStdHandle(unsigned);
__declspec(dllimport) int WriteFile(H, const void *, unsigned, unsigned *, void *);
__declspec(dllimport) void ExitProcess(unsigned);

static void require(int ok, unsigned code) {
    if (!ok) ExitProcess(code);
}

void entry(void) {
    H module = LoadLibraryW(L"removal-peer.dll");
    require(module != 0, 60);
    unsigned (*identity)(void) = (unsigned (*)(void))GetProcAddress(module, "BundleIdentity");
    require(identity && identity() == EXPECT_DLL, 61);
    require(FreeLibrary(module), 62);

    const H hkcu = UINT64_C(0xffffffff80000001);
    static const W key_name[] = L"Software\\EngacerRemovalPeer";
    static const W value_name[] = L"SurvivingValue";
    H key = 0;
#ifdef WRITE_VALUE
    const uint32_t expected = EXPECT_REGISTRY;
    unsigned disposition = 0;
    require(!RegCreateKeyExW(hkcu, key_name, 0, 0, 0, 3, 0, &key, &disposition), 63);
    require(disposition == 1, 64);
    require(!RegSetValueExW(key, value_name, 0, 4, &expected, sizeof(expected)), 65);
#else
    require(!RegOpenKeyExW(hkcu, key_name, 0, 1, &key), 66);
#endif
    uint32_t actual = 0;
    unsigned type = 0, bytes = sizeof(actual);
    require(!RegQueryValueExW(key, value_name, 0, &type, &actual, &bytes), 67);
    require(type == 4 && bytes == sizeof(actual), 68);
    require(!RegCloseKey(key), 69);
    require(actual == EXPECT_REGISTRY, 70);
    static const char message[] = "M261208_PEER_DLL_AND_REGISTRY_VERIFIED\n";
    require(WriteFile(GetStdHandle((unsigned)-11), message, sizeof(message) - 1, &bytes, 0)
            && bytes == sizeof(message) - 1, 71);
    ExitProcess(0);
}
