#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>

static int equal(const WCHAR *left,const WCHAR *right)
{
    while (*left && *left == *right) { ++left; ++right; }
    return *left == *right;
}

void entry(void)
{
    int count = 0;
    WCHAR **args = CommandLineToArgvW(GetCommandLineW(), &count);
    if (!args || count != 4 || !equal(args[1], L"/s") ||
        !equal(args[2], L"quoted \" wide") || !equal(args[3], L"caf\u00e9\\"))
        ExitProcess(131);
    if (LocalFree(args))
        ExitProcess(132);
    static const char message[] = "M14_STARTUP_ARGUMENTS_PASS\n";
    DWORD written = 0;
    if (!WriteFile(GetStdHandle(STD_ERROR_HANDLE), message, sizeof(message) - 1, &written, 0) ||
        written != sizeof(message) - 1)
        ExitProcess(133);
    ExitProcess(0);
}
