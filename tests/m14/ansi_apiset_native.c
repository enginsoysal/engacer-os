/* Exercise exact API-set imports through the file and section providers. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

static void check(int condition, unsigned code)
{
    if (!condition) ExitProcess(code);
}

static int equal(const char *left, const char *right)
{
    while (*left && *left == *right) { ++left; ++right; }
    return *left == *right;
}

void entry(void)
{
    static const char name[] = "api-set-audit.bin";
    SetFileApisToOEM();
    check(!AreFileApisANSI() && lstrlenA(name) == sizeof(name) - 1, 200);
    check(CreateDirectoryW(L"engacer-apiset-native-87f0", 0) ||
          GetLastError() == ERROR_ALREADY_EXISTS, 201);
    check(SetCurrentDirectoryA("engacer-apiset-native-87f0"), 202);
    char path[512];
    DWORD length = GetCurrentDirectoryA(sizeof(path), path);
    static const char tail[] = "engacer-apiset-native-87f0";
    check(length < sizeof(path) && length >= sizeof(tail) - 1 &&
          equal(path + length - (sizeof(tail) - 1), tail), 203);
    HANDLE file = CreateFileA(name, GENERIC_WRITE, FILE_SHARE_READ, 0,
                              CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
    static const unsigned char payload[] = {0, 17, 253, 10};
    DWORD written = 0;
    check(file != INVALID_HANDLE_VALUE && WriteFile(file, payload, sizeof(payload), &written, 0) &&
          written == sizeof(payload) && CloseHandle(file), 204);

    DWORD attrs = GetFileAttributesA(name);
    check(attrs != INVALID_FILE_ATTRIBUTES && !(attrs & FILE_ATTRIBUTE_DIRECTORY), 205);
    check(GetFileAttributesA("definitely-missing-ee27.bin") == INVALID_FILE_ATTRIBUTES &&
          GetLastError() == ERROR_FILE_NOT_FOUND, 206);
    WIN32_FIND_DATAA row;
    HANDLE search = FindFirstFileA("api-set-*.bin", &row);
    check(search != INVALID_HANDLE_VALUE && equal(row.cFileName, name) &&
          row.nFileSizeHigh == 0 && row.nFileSizeLow == sizeof(payload) && FindClose(search), 207);

    HANDLE section = CreateFileMappingA(INVALID_HANDLE_VALUE, 0, PAGE_READWRITE, 0, 4096, 0);
    check(section != 0, 208);
    volatile unsigned char *view = MapViewOfFile(section, FILE_MAP_WRITE, 0, 0, 4096);
    check(view != 0 && view[0] == 0 && view[4095] == 0, 209);
    view[4095] = 179;
    check(CloseHandle(section) && view[4095] == 179 && UnmapViewOfFile((void *)view), 210);
    static const char marker[] = "M14_ANSI_APISET_PASS\n";
    check(WriteFile(GetStdHandle(STD_ERROR_HANDLE), marker, sizeof(marker) - 1, &written, 0) &&
          written == sizeof(marker) - 1, 211);
    ExitProcess(0);
}
