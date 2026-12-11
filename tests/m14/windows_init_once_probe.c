/* Reference probe for native run-once publication, failure and contention. */
typedef unsigned long long Word;
typedef unsigned (*ThreadProc)(void *);
typedef int (*OnceProc)(Word *, void *, void **);

__declspec(dllimport) void InitOnceInitialize(Word *);
__declspec(dllimport) int InitOnceBeginInitialize(Word *, unsigned, int *, void **);
__declspec(dllimport) int InitOnceComplete(Word *, unsigned, void *);
__declspec(dllimport) int InitOnceExecuteOnce(Word *, OnceProc, void *, void **);
__declspec(dllimport) Word CreateEventW(void *, int, int, const unsigned short *);
__declspec(dllimport) Word CreateThread(void *, Word, ThreadProc, void *, unsigned, unsigned *);
__declspec(dllimport) int SetEvent(Word);
__declspec(dllimport) unsigned WaitForSingleObject(Word, unsigned);
__declspec(dllimport) int CloseHandle(Word);
__declspec(dllimport) unsigned GetLastError(void);
__declspec(dllimport) void SetLastError(unsigned);
__declspec(dllimport) void ExitProcess(unsigned);
__declspec(dllimport) Word GetStdHandle(unsigned);
__declspec(dllimport) int WriteFile(Word, const void *, unsigned, unsigned *, void *);

static Word claimed;
static Word worker_started;
static unsigned publication, callbacks;

static void check(int condition, unsigned failure)
{
    if (!condition) ExitProcess(failure);
}

static unsigned waiter(void *arg)
{
    check(SetEvent(worker_started), 60);
    int pending = -1;
    void *context = (void *)0x70;
    check(InitOnceBeginInitialize(&claimed, 0, &pending, &context) && pending &&
          context == (void *)0x70, 61);
    publication = 0x4ab7;
    check(InitOnceComplete(&claimed, 0, arg), 62);
    return 0;
}

static int initialize(Word *once, void *arg, void **context)
{
    check(once != 0, 63);
    if (++callbacks == 1) {
        SetLastError(575);
        return 0;
    }
    *context = arg;
    return 1;
}

void entry(void)
{
    int pending = -1;
    void *context = (void *)0x70;
    check(!InitOnceBeginInitialize(&claimed, 1, &pending, &context) &&
          GetLastError() == 31 && pending == -1 && context == (void *)0x70, 64);
    check(InitOnceBeginInitialize(&claimed, 0, &pending, &context) && pending, 65);
    worker_started = CreateEventW(0, 1, 0, 0);
    Word thread = CreateThread(0, 0, waiter, (void *)0x240, 0, 0);
    check(worker_started && thread && WaitForSingleObject(worker_started, 5000) == 0, 66);
    check(WaitForSingleObject(thread, 40) == 258 && publication == 0, 67);
    check(InitOnceComplete(&claimed, 4, 0), 68);
    check(WaitForSingleObject(thread, 5000) == 0 && publication == 0x4ab7, 69);
    check(InitOnceBeginInitialize(&claimed, 1, &pending, &context) &&
          !pending && context == (void *)0x240, 70);
    check(CloseHandle(thread) && CloseHandle(worker_started), 71);

    Word asynchronous;
    InitOnceInitialize(&asynchronous);
    check(InitOnceBeginInitialize(&asynchronous, 2, &pending, 0) && pending, 72);
    check(InitOnceBeginInitialize(&asynchronous, 2, &pending, 0) && pending, 73);
    check(!InitOnceBeginInitialize(&asynchronous, 0, &pending, 0) && GetLastError() == 87, 74);
    check(!InitOnceComplete(&asynchronous, 2, (void *)0x101) && GetLastError() == 87, 75);
    check(InitOnceComplete(&asynchronous, 2, (void *)0x340), 76);
    check(!InitOnceComplete(&asynchronous, 2, (void *)0x440) && GetLastError() == 31, 77);
    check(InitOnceBeginInitialize(&asynchronous, 1, &pending, &context) &&
          !pending && context == (void *)0x340, 78);

    Word callback_once = 0;
    check(!InitOnceExecuteOnce(&callback_once, initialize, (void *)0x540, &context) &&
          GetLastError() == 575 && callbacks == 1, 79);
    check(InitOnceExecuteOnce(&callback_once, initialize, (void *)0x540, &context) &&
          context == (void *)0x540 && callbacks == 2, 80);
    check(InitOnceExecuteOnce(&callback_once, initialize, (void *)0x640, &context) &&
          context == (void *)0x540 && callbacks == 2, 81);

    static const char message[] = "M14_INIT_ONCE_PASS\n";
    unsigned written = 0;
    check(WriteFile(GetStdHandle((unsigned)-11), message, sizeof(message) - 1, &written, 0) &&
          written == sizeof(message) - 1, 82);
    ExitProcess(0);
}
