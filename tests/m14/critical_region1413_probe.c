/* Exercise scheduler-owned critical regions through the existing user APC path. */
#include <engine/windows8.h>

typedef void *handle;
#define IMPORT __declspec(dllimport)
IMPORT handle GetCurrentThread(void);
IMPORT handle CreateThread(void *, uintptr_t, unsigned (*)(void *), void *, unsigned, unsigned *);
IMPORT unsigned WaitForSingleObject(handle, unsigned);
IMPORT int GetExitCodeThread(handle, unsigned *);
IMPORT int CloseHandle(handle);
IMPORT unsigned QueueUserAPC(void (*)(uintptr_t), handle, uintptr_t);
IMPORT unsigned SleepEx(unsigned, int);
IMPORT void Sleep(unsigned);
IMPORT handle CreateEventW(void *, int, int, const uint16_t *);
IMPORT int SetEvent(handle);
IMPORT unsigned WaitForSingleObjectEx(handle, unsigned, int);
IMPORT handle GetStdHandle(unsigned);
IMPORT int WriteFile(handle, const void *, unsigned, unsigned *, void *);
IMPORT __declspec(noreturn) void ExitProcess(unsigned);

static unsigned primary_result, sibling_result, waiting_result;
typedef struct { handle entered, release; } wait_controls;

static int64_t critical_region(unsigned leave)
{
    register uint64_t fourth __asm__("r10") = 0;
    register uint64_t fifth __asm__("r8") = 0;
    uint64_t syscall = W8_SYS_PROCESSES148;
    __asm__ volatile("int $0x80" : "+a"(syscall)
                     : "D"((uint64_t)leave), "S"((uint64_t)W8_PROCESS_CRITICAL_REGION1413),
                       "d"(UINT64_C(0)), "r"(fourth), "r"(fifth)
                     : "memory", "rcx", "r11");
    return (int64_t)syscall;
}

static void record_apc(uintptr_t destination)
{
    ++*(unsigned *)destination;
}

static unsigned sibling(void *argument)
{
    (void)argument;
    if (critical_region(1) != -87)
        return 1;
    if (!QueueUserAPC(record_apc, GetCurrentThread(), (uintptr_t)&sibling_result))
        return 2;
    return SleepEx(0, 1) == 192 && sibling_result == 1 ? 0 : 3;
}

static unsigned waiting_thread(void *argument)
{
    wait_controls *controls = argument;
    if (critical_region(0) != 0 || !SetEvent(controls->entered))
        return 1;
    if (WaitForSingleObjectEx(controls->release, 10000, 1) != 0 || waiting_result != 0)
        return 2;
    if (critical_region(1) != 0 || SleepEx(0, 1) != 192 || waiting_result != 1)
        return 3;
    return 0;
}

static void check(int condition, unsigned code)
{
    if (!condition)
        ExitProcess(code);
}

void entry(void)
{
    check(critical_region(1) == -87, 206);
    check(critical_region(0) == 0 && critical_region(0) == 0, 207);
    check(QueueUserAPC(record_apc, GetCurrentThread(), (uintptr_t)&primary_result) != 0, 208);
    handle worker = CreateThread(0, 0, sibling, 0, 0, 0);
    unsigned result = 1;
    check(worker && WaitForSingleObject(worker, 10000) == 0 &&
          GetExitCodeThread(worker, &result) && result == 0 && CloseHandle(worker), 209);
    check(SleepEx(0, 1) == 0 && primary_result == 0, 210);
    check(critical_region(1) == 0 && SleepEx(0, 1) == 0 && primary_result == 0, 211);
    check(critical_region(1) == 0 && SleepEx(0, 1) == 192 && primary_result == 1, 212);
    check(SleepEx(0, 1) == 0 && primary_result == 1, 213);

    wait_controls controls = {CreateEventW(0, 0, 0, 0), CreateEventW(0, 0, 0, 0)};
    check(controls.entered && controls.release, 215);
    worker = CreateThread(0, 0, waiting_thread, &controls, 0, 0);
    check(worker && WaitForSingleObject(controls.entered, 10000) == 0, 216);
    Sleep(30);
    check(QueueUserAPC(record_apc, worker, (uintptr_t)&waiting_result) != 0, 217);
    Sleep(30);
    check(SetEvent(controls.release), 220);
    check(WaitForSingleObject(worker, 10000) == 0 && GetExitCodeThread(worker, &result) &&
          result == 0 && CloseHandle(worker), 218);
    check(CloseHandle(controls.entered) && CloseHandle(controls.release), 219);

    static const char marker[] = "M14_CRITICAL_REGION_USER_APC_PASS\n";
    unsigned written = 0;
    check(WriteFile(GetStdHandle((unsigned)-12), marker, sizeof(marker) - 1, &written, 0) &&
          written == sizeof(marker) - 1, 214);
    ExitProcess(0);
}
