#include <stdint.h>

typedef uint64_t H;
typedef uint16_t W;
__declspec(dllimport) H CreateFileW(const W *, unsigned, unsigned, void *, unsigned, unsigned, H);
__declspec(dllimport) int ReadFile(H, void *, unsigned, unsigned *, void *);
__declspec(dllimport) int WriteFile(H, const void *, unsigned, unsigned *, void *);
__declspec(dllimport) int CloseHandle(H);
__declspec(dllimport) unsigned GetModuleFileNameW(H, W *, unsigned);
__declspec(dllimport) unsigned GetEnvironmentVariableW(const W *, W *, unsigned);
__declspec(dllimport) unsigned GetTempPathW(unsigned, W *);
__declspec(dllimport) unsigned GetLastError(void);
__declspec(dllimport) H GetStdHandle(unsigned);
__declspec(dllimport) int CreateHardLinkW(const W *, const W *, void *);
__declspec(dllimport) void ExitProcess(unsigned);

static void require(int ok, unsigned code) {
    if (!ok) ExitProcess(code);
}

static void append(W path[260], unsigned at, const W *suffix) {
    unsigned i = 0;
    do {
        require(at + i < 260, 40);
        path[at + i] = suffix[i];
    } while (suffix[i++]);
}

static void read_value(const W *path, uint32_t expected, unsigned code) {
    H file = CreateFileW(path, 0x80000000u, 1, 0, 3, 128, 0);
    require(file != UINT64_MAX, code);
    uint32_t value = 0;
    unsigned bytes = 0;
    require(ReadFile(file, &value, sizeof(value), &bytes, 0) && bytes == sizeof(value), code + 1);
    require(CloseHandle(file), code + 2);
    require(value == expected, code + 3);
}

static void private_value(const W *path, uint32_t value, unsigned code) {
#ifdef WRITE_VALUES
    H file = CreateFileW(path, 0x40000000u, 0, 0, 1, 128, 0);
    require(file != UINT64_MAX, code);
    unsigned bytes = 0;
    require(WriteFile(file, &value, sizeof(value), &bytes, 0) && bytes == sizeof(value), code + 1);
    require(CloseHandle(file), code + 2);
#endif
    read_value(path, value, code + 4);
}

void entry(void) {
    W path[260];
    static const W program[] = L"C:\\Program Files\\";
    unsigned len = GetModuleFileNameW(0, path, 260);
    require(len > sizeof(program) / sizeof(*program) && len < 260, 41);
    for (unsigned i = 0; i + 1 < sizeof(program) / sizeof(*program); ++i)
        require(path[i] == program[i], 42);
    while (len && path[len - 1] != '\\') --len;
    append(path, len, L"revision-path.bin");
    read_value(path, EXPECT_VALUE, 43);
    read_value(L"C:\\Windows\\System32\\revision-path.bin", EXPECT_VALUE ^ 0x11111111u, 47);

    len = GetEnvironmentVariableW(L"USERPROFILE", path, 260);
    require(len && len < 260, 51);
    append(path, len, L"\\AppData\\Local\\revision-path.bin");
    private_value(path, EXPECT_VALUE ^ 0x22222222u, 52);
    append(path, len, L"\\AppData\\Roaming\\revision-path.bin");
    private_value(path, EXPECT_VALUE ^ 0x33333333u, 60);

    len = GetTempPathW(260, path);
    require(len && len < 260 && path[len - 1] == '\\', 68);
    append(path, len, L"revision-path.bin");
    private_value(path, EXPECT_VALUE ^ 0x44444444u, 69);

    H foreign = CreateFileW(FOREIGN_PROGRAM, 0x80000000u, 1, 0, 3, 128, 0);
    require(foreign == UINT64_MAX && GetLastError() == 5, 77);
    append(path, len, L"revision-path-link.bin");
    require(!CreateHardLinkW(path, FOREIGN_PROGRAM, 0) && GetLastError() == 50, 78);
    static const char message[] = "M261207_PATH_VIEWS_VERIFIED\n";
    unsigned bytes = 0;
    require(WriteFile(GetStdHandle((unsigned)-11), message, sizeof(message) - 1, &bytes, 0)
            && bytes == sizeof(message) - 1, 79);
    ExitProcess(0);
}
