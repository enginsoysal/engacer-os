/* Exercise ANSI reads of a real value written through the Unicode API. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

static void check(int good, UINT code)
{
    if (!good) ExitProcess(code);
}

void entry(void)
{
    const WCHAR path[] = L"Software\\EngacerAuditAnsi205";
    const char ansi_path[] = "Software\\EngacerAuditAnsi205";
    const WCHAR text[] = L"first\0second\0";
    const DWORD number = 0x1af07bc5;
    HKEY writer = 0, reader = 0;
    DWORD disposition = 0;
    check(RegCreateKeyExW(HKEY_CURRENT_USER, path, 0, 0, 0, KEY_SET_VALUE,
                         0, &writer, &disposition) == ERROR_SUCCESS &&
          disposition == REG_CREATED_NEW_KEY, 20);
    check(RegSetValueExW(writer, L"Text", 0, REG_MULTI_SZ, (const BYTE *)text,
                         sizeof(text)) == ERROR_SUCCESS, 21);
    check(RegSetValueExW(writer, L"Number", 0, REG_DWORD, (const BYTE *)&number,
                         sizeof(number)) == ERROR_SUCCESS, 22);
    check(RegCloseKey(writer) == ERROR_SUCCESS, 23);
    check(RegOpenKeyExA(HKEY_CURRENT_USER, ansi_path, 0, KEY_QUERY_VALUE, &reader)
          == ERROR_SUCCESS, 24);
    DWORD type = 0, bytes = 0;
    check(RegQueryValueExA(reader, "Text", 0, &type, 0, &bytes) == ERROR_SUCCESS &&
          type == REG_MULTI_SZ && bytes == 14, 25);
    BYTE data[14];
    bytes = 4;
    check(RegQueryValueExA(reader, "Text", 0, &type, data, &bytes) == ERROR_MORE_DATA &&
          bytes == sizeof(data), 26);
    check(RegQueryValueExA(reader, "Text", 0, &type, data, &bytes) == ERROR_SUCCESS, 27);
    static const char expected[] = "first\0second\0";
    for (unsigned i = 0; i < sizeof(data); ++i) check(data[i] == expected[i], 28);
    DWORD result = 0;
    bytes = sizeof(result);
    check(RegQueryValueExA(reader, "Number", 0, &type, (BYTE *)&result, &bytes)
          == ERROR_SUCCESS && type == REG_DWORD && bytes == sizeof(result) &&
          result == number, 29);
    check(RegQueryValueExA(reader, "Missing", 0, 0, 0, 0) == ERROR_FILE_NOT_FOUND, 30);
    check(RegCloseKey(reader) == ERROR_SUCCESS, 31);
    check(RegDeleteKeyW(HKEY_CURRENT_USER, path) == ERROR_SUCCESS, 32);
    static const char pass[] = "M14_ANSI_REGISTRY_PASS\n";
    DWORD written = 0;
    check(WriteFile(GetStdHandle(STD_ERROR_HANDLE), pass, sizeof(pass) - 1, &written, 0) &&
          written == sizeof(pass) - 1, 33);
    ExitProcess(0);
}
