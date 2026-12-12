#include <stdint.h>

typedef uint64_t H;
typedef uint16_t W;
__declspec(dllimport) int RegCreateKeyExW(H, const W *, unsigned, W *, unsigned, unsigned, void *, H *, unsigned *);
__declspec(dllimport) int RegOpenKeyExW(H, const W *, unsigned, unsigned, H *);
__declspec(dllimport) int RegSetValueExW(H, const W *, unsigned, unsigned, const void *, unsigned);
__declspec(dllimport) int RegQueryValueExW(H, const W *, unsigned *, unsigned *, void *, unsigned *);
__declspec(dllimport) int RegCloseKey(H);
__declspec(dllimport) H GetStdHandle(unsigned);
__declspec(dllimport) int WriteFile(H, const void *, unsigned, unsigned *, void *);
__declspec(dllimport) void ExitProcess(unsigned);

static void require(int condition, unsigned code) {
    if (!condition) ExitProcess(code);
}

void entry(void) {
    const H hkcu = UINT64_C(0xffffffff80000001);
    static const W key_name[] = L"Software\\EngacerRegistryRevision";
    static const W value_name[] = L"SharedValue";
    H key = 0;
#ifdef WRITE_VALUE
    unsigned disposition = 0;
    const uint32_t expected = EXPECT_VALUE;
    require(!RegCreateKeyExW(hkcu, key_name, 0, 0, 0, 3, 0, &key, &disposition), 71);
    require(disposition == 1, 72);
    require(!RegSetValueExW(key, value_name, 0, 4, &expected, sizeof(expected)), 73);
#else
    require(!RegOpenKeyExW(hkcu, key_name, 0, 1, &key), 74);
#endif
    uint32_t actual = 0;
    unsigned type = 0, bytes = sizeof(actual);
    require(!RegQueryValueExW(key, value_name, 0, &type, &actual, &bytes), 75);
    require(type == 4 && bytes == sizeof(actual), 76);
    require(!RegCloseKey(key), 77);
    char message[] = "M261206_REG_DWORD=00000000\n";
    for (unsigned i = 0; i < 8; ++i)
        message[18 + i] = "0123456789abcdef"[(actual >> (28 - i * 4)) & 15];
    unsigned written = 0;
    require(WriteFile(GetStdHandle((unsigned)-11), message, sizeof(message) - 1, &written, 0)
            && written == sizeof(message) - 1, 78);
    require(actual == EXPECT_VALUE, 79);
    ExitProcess(0);
}
