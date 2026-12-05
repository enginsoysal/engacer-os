#include <stdint.h>
#include <stddef.h>

typedef void *handle;
typedef struct { handle process, thread; unsigned pid, tid; } process_info;
__declspec(dllimport) int CreateProcessW(const wchar_t *, wchar_t *, void *, void *, int, unsigned, void *, const wchar_t *, void *, process_info *);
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

static const wchar_t executable[] = L"C:\\Program Files\\7-Zip\\sqldiff.exe";
static const wchar_t *volatile image = executable;
static wchar_t command[] =
    L"\"C:\\Program Files\\7-Zip\\sqldiff.exe\" \"C:\\Program Files\\7-Zip\\before.db\" \"C:\\Program Files\\7-Zip\\after.db\"";

void entry(void) {
    uint64_t startup[13] = {104};
    process_info child = {0};
    unsigned inherit = 0;
#ifdef CAPTURE_PIPE
    struct { unsigned size; void *descriptor; int inherit; } security = {24, 0, 1};
    handle reader, writer;
    if (!CreatePipe(&reader, &writer, &security, 4096) || !SetHandleInformation(reader, 1, 0))
        ExitProcess(0x50000u | GetLastError());
    startup[7] = 0x100u;
    startup[10] = (uint64_t)(uintptr_t)GetStdHandle(-10);
    startup[11] = (uint64_t)(uintptr_t)writer;
    startup[12] = (uint64_t)(uintptr_t)writer;
    inherit = 1;
#endif
    if (!CreateProcessW(image, command, 0, 0, inherit, 0, 0, 0, startup, &child))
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
