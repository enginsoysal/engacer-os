/* Hold a real callback until two concurrent waiters have entered. */
typedef unsigned long long HANDLE;
typedef long long DUE_TIME;

__declspec(dllimport) HANDLE CreateEventW(void *, int, int, const unsigned short *);
__declspec(dllimport) int SetEvent(HANDLE);
__declspec(dllimport) int CloseHandle(HANDLE);
__declspec(dllimport) unsigned WaitForSingleObject(HANDLE, unsigned);
__declspec(dllimport) HANDLE CreateThread(void *, HANDLE, unsigned (*)(void *),
                                         void *, unsigned, unsigned *);
__declspec(dllimport) int GetExitCodeThread(HANDLE, unsigned *);
__declspec(dllimport) HANDLE CreateThreadpoolTimer(void (*)(void *, void *, HANDLE),
                                                  void *, void *);
__declspec(dllimport) void SetThreadpoolTimer(HANDLE, const DUE_TIME *, unsigned, unsigned);
__declspec(dllimport) void WaitForThreadpoolTimerCallbacks(HANDLE, int);
__declspec(dllimport) void CloseThreadpoolTimer(HANDLE);
__declspec(dllimport) HANDLE GetStdHandle(unsigned);
__declspec(dllimport) int WriteFile(HANDLE, const void *, unsigned, unsigned *, void *);
__declspec(dllimport) void ExitProcess(unsigned);

typedef struct {
    HANDLE timer, entered;
    int cancel;
} waiter;

static HANDLE callback_entered, callback_release, callback_finished;
static const char message[] = "M14_TIMER_WAIT_PASS\n";
static const char *volatile output = message;

static void check(int condition, unsigned failure)
{
    if (!condition)
        ExitProcess(failure);
}

static void callback(void *instance, void *context, HANDLE timer)
{
    (void)instance;
    (void)context;
    (void)timer;
    check(SetEvent(callback_entered), 10);
    check(WaitForSingleObject(callback_release, 10000) == 0, 11);
    check(SetEvent(callback_finished), 12);
}

static unsigned wait_callback(void *context)
{
    const waiter *job = context;
    check(SetEvent(job->entered), 13);
    WaitForThreadpoolTimerCallbacks(job->timer, job->cancel);
    return WaitForSingleObject(callback_finished, 0) == 0 ? 17 : 18;
}

void entry(void)
{
    callback_entered = CreateEventW(0, 1, 0, 0);
    callback_release = CreateEventW(0, 1, 0, 0);
    callback_finished = CreateEventW(0, 1, 0, 0);
    HANDLE timer = CreateThreadpoolTimer(callback, 0, 0);
    check(callback_entered && callback_release && callback_finished && timer, 1);
    DUE_TIME due = -10000;
    SetThreadpoolTimer(timer, &due, 0, 0);
    check(WaitForSingleObject(callback_entered, 5000) == 0, 2);
    SetThreadpoolTimer(timer, 0, 0, 0);
    waiter jobs[2];
    HANDLE threads[2];
    for (unsigned index = 0; index < 2; ++index) {
        jobs[index].timer = timer;
        jobs[index].entered = CreateEventW(0, 1, 0, 0);
        jobs[index].cancel = (int)index;
        threads[index] = CreateThread(0, 0, wait_callback, &jobs[index], 0, 0);
        check(jobs[index].entered && threads[index], 3);
        check(WaitForSingleObject(jobs[index].entered, 5000) == 0, 4);
    }
    for (unsigned index = 0; index < 2; ++index)
        check(WaitForSingleObject(threads[index], 100) == 258, 5);
    check(SetEvent(callback_release), 6);
    for (unsigned index = 0; index < 2; ++index) {
        unsigned code = 0;
        check(WaitForSingleObject(threads[index], 5000) == 0, 7);
        check(GetExitCodeThread(threads[index], &code) && code == 17, 8);
        check(CloseHandle(threads[index]) && CloseHandle(jobs[index].entered), 9);
    }
    WaitForThreadpoolTimerCallbacks(timer, 1);
    CloseThreadpoolTimer(timer);
    check(CloseHandle(callback_entered) && CloseHandle(callback_release)
          && CloseHandle(callback_finished), 14);
    unsigned written = 0;
    check(WriteFile(GetStdHandle((unsigned)-11), output, sizeof(message) - 1, &written, 0)
          && written == sizeof(message) - 1, 15);
    ExitProcess(0);
}
