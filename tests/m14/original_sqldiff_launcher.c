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

static const wchar_t executable[] = L"C:\\Program Files\\7-Zip\\sqldiff.exe";
static const wchar_t *volatile image = executable;
static wchar_t command[] =
    L"\"C:\\Program Files\\7-Zip\\sqldiff.exe\" \"C:\\Program Files\\7-Zip\\before.db\" \"C:\\Program Files\\7-Zip\\after.db\"";

void entry(void) {
    uint64_t startup[13] = {104};
    process_info child = {0};
    if (!CreateProcessW(image, command, 0, 0, 0, 0, 0, 0, startup, &child))
        ExitProcess(0x10000u | GetLastError());
    if (WaitForSingleObject(child.process, 30000) != 0) ExitProcess(0x20000u);
    unsigned result;
    if (!GetExitCodeProcess(child.process, &result)) ExitProcess(0x30000u | GetLastError());
    if (!CloseHandle(child.thread) || !CloseHandle(child.process)) ExitProcess(0x40000u | GetLastError());
    ExitProcess(result);
}
