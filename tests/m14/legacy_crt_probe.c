/* Reference digests cover every legacy MSVCRT wide code unit and lead byte. */
typedef unsigned long long U64;
typedef unsigned short WCHAR;

__declspec(dllimport) void ExitProcess(unsigned);
__declspec(dllimport) void _amsg_exit(unsigned);

#ifdef CHECK_FATAL_CRT
void entry(void)
{
    _amsg_exit(8);
    ExitProcess(1);
}
#else
__declspec(dllimport) int _setmbcp(int);
__declspec(dllimport) int _getmbcp(void);
__declspec(dllimport) int _ismbblead(unsigned);
__declspec(dllimport) int iswdigit(WCHAR);
__declspec(dllimport) int *_errno(void);
__declspec(dllimport) int _callnewh(U64);
__declspec(dllimport) U64 GetModuleHandleW(const WCHAR *);
__declspec(dllimport) void *GetProcAddress(U64, const char *);
__declspec(dllimport) U64 GetStdHandle(unsigned);
__declspec(dllimport) int WriteFile(U64, const void *, unsigned, unsigned *, void *);

typedef int (*handler)(U64);
static unsigned calls;
static U64 last_request;
static int decision;
static const char message[] = "M14_LEGACY_CRT_PASS\n";
static const char *volatile output = message;

static int allocate(U64 bytes)
{
    ++calls;
    last_request = bytes;
    return decision;
}

static void check(int condition, unsigned failure)
{
    if (!condition)
        ExitProcess(failure);
}

void entry(void)
{
    unsigned digest = 2166136261u;
    for (unsigned i = 0; i < 65536; ++i)
        digest = (digest ^ (unsigned)iswdigit((WCHAR)i)) * 16777619u;
    check(digest == 0xabed9119u, 1);
    static const struct { int cp; unsigned digest; } classes[] = {
        {0, 0xe6a1d1c5u}, {932, 0x8fa515f9u}, {936, 0xf039b8d7u},
        {949, 0xf039b8d7u}, {950, 0xf039b8d7u}, {1361, 0x3bf26d4du},
    };
    for (unsigned i = 0; i < sizeof(classes) / sizeof(*classes); ++i) {
        check(_setmbcp(classes[i].cp) == 0 && _getmbcp() == classes[i].cp, 2);
        digest = 2166136261u;
        for (unsigned byte = 0; byte < 256; ++byte)
            digest = (digest ^ (unsigned)_ismbblead(byte)) * 16777619u;
        check(digest == classes[i].digest, 3);
    }
    *_errno() = 0;
    check(_setmbcp(9999) == -1 && *_errno() == 22 && _getmbcp() == 1361, 4);

    U64 module = GetModuleHandleW(L"msvcrt.dll");
    typedef handler (*setter)(handler);
    typedef handler (*query)(void);
    setter set = (setter)GetProcAddress(module, "?_set_new_handler@@YAP6AH_K@ZP6AH0@Z@Z");
    query get = (query)GetProcAddress(module, "?_query_new_handler@@YAP6AH_K@ZXZ");
    check(set && get && !get() && !_callnewh(123), 5);
    check(!set(allocate) && get() == allocate, 6);
    check(!_callnewh(123) && calls == 1 && last_request == 123, 7);
    decision = -42;
    check(_callnewh(0x100000001ULL) == 1 && calls == 2 && last_request == 0x100000001ULL, 8);
    check(set(0) == allocate && !get() && !_callnewh(123) && calls == 2, 9);
    unsigned written = 0;
    check(WriteFile(GetStdHandle((unsigned)-11), output, sizeof(message) - 1, &written, 0)
          && written == sizeof(message) - 1, 10);
    ExitProcess(0);
}
#endif
