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
