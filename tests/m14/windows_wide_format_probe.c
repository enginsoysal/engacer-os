/* Run the same legacy variadic ABI probe on Windows and Engacer. */
typedef unsigned short WCHAR;
typedef unsigned long long U64;
typedef __builtin_va_list arguments;
int _fltused;

__declspec(dllimport) int _vsnwprintf(WCHAR *, U64, const WCHAR *, arguments);
__declspec(dllimport) void ExitProcess(unsigned);
__declspec(dllimport) U64 GetStdHandle(unsigned);
__declspec(dllimport) int WriteFile(U64, const void *, unsigned, unsigned *, void *);

static int format(WCHAR *buffer, U64 count, const WCHAR *pattern, ...)
{
    arguments args;
    __builtin_va_start(args, pattern);
    int result = _vsnwprintf(buffer, count, pattern, args);
    __builtin_va_end(args);
    return result;
}

static void check(WCHAR *buffer, unsigned count, int actual, int expected,
                  const WCHAR *output, unsigned failure)
{
    if (actual != expected || buffer[count] != 0xdada)
        ExitProcess(failure);
    for (unsigned i = 0; i < count; ++i) {
        if (buffer[i] != output[i])
            ExitProcess(failure);
        if (!output[i])
            break;
    }
}

void entry(void)
{
    WCHAR buffer[65];
    buffer[3] = 0xdada;
    check(buffer, 3, format(buffer, 3, L"abc"), 3, L"abc", 11);
    buffer[2] = 0xdada;
    check(buffer, 2, format(buffer, 2, L"abc"), -1, L"ab", 12);
    buffer[64] = 0xdada;
    check(buffer, 64, format(buffer, 64, L"%*.*I64d|%#x|%s/%S", -10, 5,
                            -42LL, 0x7fu, L"wide", "byte"),
          25, L"-00042    |0x7f|wide/byte", 13);
    check(buffer, 64, format(buffer, 64, L"%+.4f|%.2e|%.2g", -0.0, 0.125, 1.25),
          21, L"-0.0000|1.25e-001|1.3", 14);
    check(buffer, 64, format(buffer, 64, L"%.0f|%.13a", 9.5, 0.1),
          23, L"10|0x1.999999999999ap-4", 15);
    static const char message[] = "M14_WIDE_FORMAT_PASS\n";
    unsigned written = 0;
    if (!WriteFile(GetStdHandle((unsigned)-11), message, sizeof(message) - 1, &written, 0)
        || written != sizeof(message) - 1)
        ExitProcess(16);
    ExitProcess(0);
}
