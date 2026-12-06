#include <stdint.h>
#include <stddef.h>

typedef void *handle;
typedef struct { handle process, thread; unsigned pid, tid; } process_info;
typedef struct {
    unsigned size;
    wchar_t *reserved, *desktop, *title;
    unsigned x, y, width, height, columns, rows, fill, flags;
    uint16_t show, reserved_bytes;
    void *reserved_data;
    handle input, output, error;
} startup_info;
_Static_assert(sizeof(startup_info) == 104 && offsetof(startup_info, flags) == 60,
               "Win64 STARTUPINFOW layout");
__declspec(dllimport) int CreateProcessW(const wchar_t *, wchar_t *, void *, void *, int, unsigned, void *, const wchar_t *, startup_info *, process_info *);
__declspec(dllimport) unsigned WaitForSingleObject(handle, unsigned);
__declspec(dllimport) int GetExitCodeProcess(handle, unsigned *);
__declspec(dllimport) int CloseHandle(handle);
__declspec(dllimport) unsigned GetLastError(void);
__declspec(dllimport) __declspec(noreturn) void ExitProcess(unsigned);

#ifdef CAPTURE_PIPE
__declspec(dllimport) int CreatePipe(handle *, handle *, void *, unsigned);
__declspec(dllimport) int SetHandleInformation(handle, unsigned, unsigned);
__declspec(dllimport) int ReadFile(handle, void *, unsigned, unsigned *, void *);
__declspec(dllimport) int WriteFile(handle, const void *, unsigned, unsigned *, void *);
__declspec(dllimport) handle GetStdHandle(int);
#endif

#ifdef STARTUP_ARGUMENTS
#include "startup-arguments.h"
#elif defined(IO_CONTROL)
__declspec(dllimport) wchar_t *GetCommandLineW(void);
__declspec(dllimport) unsigned GetFileType(handle);
__declspec(dllimport) handle CreateFileW(const wchar_t *, unsigned, unsigned, void *, unsigned, unsigned, handle);

static const wchar_t executable[] = L"C:\\Program Files\\7-Zip\\sqldiff-launcher.exe";
static wchar_t command[] =
    L"\"C:\\Program Files\\7-Zip\\sqldiff-launcher.exe\" --io-control "
    L"\"C:\\Program Files\\7-Zip\\before.db\" \"C:\\Program Files\\7-Zip\\after.db\"";

static unsigned measure(const wchar_t *name) {
    handle file = CreateFileW(name, 0x80000000u, 1, 0, 3, 0x80, 0);
    if (file == (handle)(uintptr_t)-1) ExitProcess(0x90000u | GetLastError());
    unsigned hash = 2166136261u, count;
    unsigned char buffer[1024];
    do {
        if (!ReadFile(file, buffer, sizeof(buffer), &count, 0)) ExitProcess(0xa0000u | GetLastError());
        for (unsigned i = 0; i < count; ++i) hash = (hash ^ buffer[i]) * 16777619u;
    } while (count);
    if (!CloseHandle(file)) ExitProcess(0xb0000u | GetLastError());
    return hash;
}

static void io_control(void) {
    wchar_t *cursor = GetCommandLineW();
    if (*cursor == '"') {
        ++cursor;
        while (*cursor && *cursor != '"') ++cursor;
        if (*cursor) ++cursor;
    } else {
        while (*cursor && *cursor != ' ') ++cursor;
    }
    while (*cursor == ' ') ++cursor;
    if (!*cursor) return;
    const wchar_t flag[] = L"--io-control";
    for (unsigned i = 0; flag[i]; ++i) {
        if (*cursor++ != flag[i]) ExitProcess(0xc0002u);
    }
    if (GetFileType(GetStdHandle(-11)) != 3 || GetFileType(GetStdHandle(-12)) != 3)
        ExitProcess(0xc0003u);
    unsigned hashes[2];
    for (unsigned file = 0; file < 2; ++file) {
        while (*cursor == ' ') ++cursor;
        if (*cursor++ != '"') ExitProcess(0xc0000u);
        wchar_t path[256];
        unsigned n = 0;
        while (*cursor && *cursor != '"' && n < 255) path[n++] = *cursor++;
        if (*cursor++ != '"') ExitProcess(0xc0001u);
        path[n] = 0;
        hashes[file] = measure(path);
    }
    const char digits[] = "0123456789abcdef";
    for (unsigned file = 0; file < 2; ++file) {
        char label[] = "SQLDIFF_IO 00000000\n";
        for (unsigned i = 0; i < 8; ++i) label[11 + i] = digits[(hashes[file] >> (28 - i * 4)) & 15u];
        unsigned sent;
        if (!WriteFile(GetStdHandle(file ? -12 : -11), label, sizeof(label) - 1, &sent, 0)
                || sent != sizeof(label) - 1) ExitProcess(0xd0000u | GetLastError());
    }
    ExitProcess(0);
}
#elif defined(SQLITE_WRITE)
static const wchar_t executable[] = L"C:\\Program Files\\7-Zip\\sqlite3.exe";
static wchar_t command[] =
    L"\"C:\\Program Files\\7-Zip\\sqlite3.exe\" -batch -bail "
    L"\"C:\\Users\\Owner\\Documents\\audit-write.db\" "
    L"\"BEGIN; DELETE FROM sample WHERE id=65; ROLLBACK; "
    L"BEGIN; UPDATE sample SET value=value||'!' WHERE id=67; "
    L"INSERT INTO sample VALUES(100, 'persisted'); COMMIT; "
    L"SELECT id,hex(value) FROM sample ORDER BY id;\"";
#elif defined(SQLITE_SHELL)
static const wchar_t executable[] = L"C:\\Program Files\\7-Zip\\sqlite3.exe";
static wchar_t command[] =
    L"\"C:\\Program Files\\7-Zip\\sqlite3.exe\" -batch -readonly "
    L"\"C:\\Program Files\\7-Zip\\after.db\" \"SELECT id,hex(value) FROM sample ORDER BY id;\"";
#else
static const wchar_t executable[] = L"C:\\Program Files\\7-Zip\\sqldiff.exe";
static wchar_t command[] =
    L"\"C:\\Program Files\\7-Zip\\sqldiff.exe\" "
#ifdef CHANGESET
    L"--changeset \"C:\\Users\\Owner\\Documents\\actual.changeset\" "
#endif
    L"\"C:\\Program Files\\7-Zip\\before.db\" \"C:\\Program Files\\7-Zip\\after.db\"";
#endif
#ifdef CONSOLE_CONTROL
__declspec(dllimport) handle GetStdHandle(int);
__declspec(dllimport) handle CreateFileW(const wchar_t *, unsigned, unsigned, void *, unsigned, unsigned, handle);
__declspec(dllimport) unsigned GetFileType(handle);
__declspec(dllimport) int WriteConsoleW(handle, const wchar_t *, unsigned, unsigned *, void *);

static void console_control(void) {
    handle original = GetStdHandle(-11);
    handle invalid = (handle)(uintptr_t)-1;
    handle first = CreateFileW(L"CONOUT$", 0x40000000u, 3, 0, 3, 0, 0);
    handle second = CreateFileW(L"conout$", 0x40000000u, 3, 0, 3, 0, 0);
    if (first == invalid || second == invalid || first == second || first == original
            || second == original || GetFileType(first) != 2 || GetFileType(second) != 2)
        ExitProcess(0xe0000u | GetLastError());
    unsigned written;
    if (!WriteConsoleW(first, L"CONOUT_FIRST\n", 13, &written, 0) || written != 13)
        ExitProcess(0xe1000u | GetLastError());
    if (!CloseHandle(first) || WriteConsoleW(first, L"stale", 5, &written, 0) || GetLastError() != 6)
        ExitProcess(0xe2000u | GetLastError());
    if (CreateFileW(L"CONOUT$", 0x40000000u, 3, 0, 2, 0, 0) != invalid)
        ExitProcess(0xe3000u);
    if (GetStdHandle(-11) != original
            || !WriteConsoleW(second, L"CONOUT_SECOND\n", 14, &written, 0) || written != 14
            || !CloseHandle(second))
        ExitProcess(0xe4000u | GetLastError());
}
#endif

static const wchar_t *volatile image = executable;

void entry(void) {
#ifdef CONSOLE_CONTROL
    console_control();
#endif
#ifdef IO_CONTROL
    io_control();
#endif
    startup_info startup = {.size = sizeof(startup)};
    process_info child = {0};
    unsigned inherit = 0;
#ifdef CAPTURE_PIPE
    struct { unsigned size; void *descriptor; int inherit; } security = {24, 0, 1};
    handle reader, writer;
    if (!CreatePipe(&reader, &writer, &security, 4096) || !SetHandleInformation(reader, 1, 0))
        ExitProcess(0x50000u | GetLastError());
    startup.flags = 0x100u;
    startup.input = GetStdHandle(-10);
    startup.output = writer;
    startup.error = writer;
    inherit = 1;
#endif
    if (!CreateProcessW(image, command, 0, 0, inherit, 0, 0, 0, &startup, &child))
        ExitProcess(0x10000u | GetLastError());
#ifdef CAPTURE_PIPE
    if (!CloseHandle(writer)) ExitProcess(0x60000u | GetLastError());
    char bytes[2048];
    unsigned count, written;
    while (ReadFile(reader, bytes, sizeof(bytes), &count, 0) && count) {
        if (!WriteFile(GetStdHandle(-11), bytes, count, &written, 0) || written != count)
            ExitProcess(0x70000u | GetLastError());
    }
    if (GetLastError() != 109 || !CloseHandle(reader)) ExitProcess(0x80000u | GetLastError());
#endif
    if (WaitForSingleObject(child.process, 30000) != 0) ExitProcess(0x20000u);
    unsigned result;
    if (!GetExitCodeProcess(child.process, &result)) ExitProcess(0x30000u | GetLastError());
    if (!CloseHandle(child.thread) || !CloseHandle(child.process)) ExitProcess(0x40000u | GetLastError());
    ExitProcess(result);
}
