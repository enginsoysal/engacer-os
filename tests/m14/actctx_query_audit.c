#include <stddef.h>
#include <stdint.h>

typedef void *handle;
__declspec(dllimport) handle GetModuleHandleW(const uint16_t *);
__declspec(dllimport) handle GetStdHandle(unsigned);
__declspec(dllimport) unsigned GetLastError(void);
__declspec(dllimport) void SetLastError(unsigned);
__declspec(dllimport) int QueryActCtxW(unsigned, handle, const void *, unsigned, void *, size_t, size_t *);
__declspec(dllimport) int WriteFile(handle, const void *, unsigned, unsigned *, void *);
__declspec(dllimport) __declspec(noreturn) void ExitProcess(unsigned);

static void number(unsigned value, char delimiter) {
    char text[12];
    unsigned at = sizeof(text), written = 0;
    text[--at] = delimiter;
    do {
        text[--at] = '0' + value % 10;
        value /= 10;
    } while (value);
    WriteFile(GetStdHandle((unsigned)-11), text + at, sizeof(text) - at, &written, 0);
}

#ifndef FORMAT_MESSAGE_AUDIT
static void query(handle module, unsigned info, unsigned capacity) {
    uint8_t bytes[256];
    for (unsigned i = 0; i < sizeof(bytes); ++i) bytes[i] = 0xa5;
    size_t used = 999;
    SetLastError(456);
    unsigned ok = QueryActCtxW(8, module, 0, info, capacity ? bytes : 0, capacity, &used);
    unsigned error = GetLastError();
    unsigned changed = 0;
    for (unsigned i = 0; i < sizeof(bytes); ++i) changed += bytes[i] != 0xa5;
    static const char tag[] = "ACTCTX_AUDIT ";
    static const char *volatile tag_address = tag;
    unsigned written = 0;
    WriteFile(GetStdHandle((unsigned)-11), tag_address, sizeof(tag) - 1, &written, 0);
    number(info, ' ');
    number(capacity, ' ');
    number(ok, ' ');
    number(error, ' ');
    number((unsigned)used, ' ');
    number(changed, '\n');
}

void entry(void) {
    handle module = GetModuleHandleW(0);
    if (!module) ExitProcess(1);
    query(module, 2, 64);
    query(module, 6, 0);
    query(module, 6, 1);
    query(module, 6, 64);
    query(module, 6, 256);
    ExitProcess(0);
}

#else
__declspec(dllimport) unsigned FormatMessageA(unsigned, const void *, unsigned, unsigned, char *, unsigned, void *);
__declspec(dllimport) unsigned FormatMessageW(unsigned, const void *, unsigned, unsigned, uint16_t *, unsigned, void *);

static void print_format(unsigned wide, unsigned code, unsigned returned,
                         unsigned error, unsigned hash, unsigned untouched) {
    static const char tag[] = "FORMAT_AUDIT ";
    static const char *volatile tag_address = tag;
    unsigned written = 0;
    WriteFile(GetStdHandle((unsigned)-11), tag_address, sizeof(tag) - 1, &written, 0);
    number(wide, ' ');
    number(code, ' ');
    number(returned, ' ');
    number(error, ' ');
    number(hash, ' ');
    number(untouched, '\n');
}

static unsigned message(unsigned wide, unsigned code, unsigned capacity, unsigned report) {
    uint16_t w[128]; char a[128];
    for (unsigned i = 0; i < 128; ++i) { w[i] = 0x7f; a[i] = 0x7f; }
    SetLastError(456);
    unsigned n = wide ? FormatMessageW(0x1200, 0, code, 0x409, w, capacity, 0)
                      : FormatMessageA(0x1200, 0, code, 0x409, a, capacity, 0);
    unsigned error = GetLastError(), hash = 2166136261u, unchanged = 1;
    for (unsigned i = 0; i < 128; ++i) {
        unsigned ch = wide ? w[i] : (uint8_t)a[i];
        if (ch != 0x7f) unchanged = 0;
        if (i < n) hash = (hash ^ ch) * 16777619u;
    }
    if (report) print_format(wide, code, n, error, hash, unchanged);
    return n == 0 && error == 317 && unchanged;
}

void entry(void) {
    static const unsigned codes[] = {0, 2, 3, 5, 6, 8, 14, 19, 29, 30, 50, 80, 183, 223, 1117};
    for (unsigned wide = 0; wide < 2; ++wide) {
        for (unsigned i = 0; i < sizeof(codes) / sizeof(*codes); ++i) message(wide, codes[i], 128, 1);
        unsigned rng = 1413, rejected = 0;
        for (unsigned i = 0; i < 128; ++i) {
            rng = rng * 1664525u + 1013904223u;
            rejected += message(wide, 0xe0000000u | (rng & 0x0fffffffu), 128, 0);
        }
        print_format(wide, UINT32_MAX, rejected, 128, 0, 0);
    }
    ExitProcess(0);
}
#endif
