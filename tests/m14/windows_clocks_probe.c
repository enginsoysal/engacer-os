/* Compare imported clocks with elapsed sleep and the kernel's UTC FILETIME. */
typedef unsigned long long U64;
typedef long long I64;

__declspec(dllimport) unsigned timeGetTime(void);
__declspec(dllimport) I64 time(I64 *);
__declspec(dllimport) I64 _time64(I64 *);
__declspec(dllimport) void GetSystemTimeAsFileTime(U64 *);
__declspec(dllimport) void Sleep(unsigned);
__declspec(dllimport) U64 GetStdHandle(unsigned);
__declspec(dllimport) int WriteFile(U64, const void *, unsigned, unsigned *, void *);
__declspec(dllimport) void ExitProcess(unsigned);

static const char message[] = "M14_WINDOWS_CLOCKS_PASS\n";
static const char *volatile output = message;

static I64 epoch_seconds(U64 filetime)
{
    const U64 epoch = 116444736000000000ULL;
    return filetime >= epoch ? (I64)((filetime - epoch) / 10000000) : -1;
}

static void print_number(U64 value)
{
    char digits[22];
    unsigned offset = sizeof(digits) - 1;
    unsigned written = 0;
    digits[offset] = '\n';
    do {
        digits[--offset] = (char)('0' + value % 10);
        value /= 10;
    } while (value);
    if (!WriteFile(GetStdHandle((unsigned)-11), digits + offset,
                   sizeof(digits) - offset, &written, 0)
        || written != sizeof(digits) - offset)
        ExitProcess(3);
}

void entry(void)
{
    U64 utc_before = 0, utc_after = 0;
    I64 saved = -1;
    GetSystemTimeAsFileTime(&utc_before);
    I64 utc = time(&saved);
    I64 utc64 = _time64(0);
    GetSystemTimeAsFileTime(&utc_after);
    if (utc <= 0 || utc != saved || utc < epoch_seconds(utc_before)
        || utc64 < utc || utc64 > epoch_seconds(utc_after))
        ExitProcess(1);

    unsigned monotonic = timeGetTime();
    Sleep(150);
    unsigned elapsed = timeGetTime() - monotonic;
    if (elapsed < 100 || elapsed > 5000)
        ExitProcess(2);

    print_number((U64)utc);
    print_number(elapsed);
    unsigned written = 0;
    if (!WriteFile(GetStdHandle((unsigned)-11), output, sizeof(message) - 1, &written, 0)
        || written != sizeof(message) - 1)
        ExitProcess(3);
    ExitProcess(0);
}
