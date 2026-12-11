/* Verify the public Advapi32 activity-ID contract in ordinary x64 code. */
typedef unsigned long long U64;
typedef struct { U64 low, high; } activity_id;

__declspec(dllimport) unsigned EventActivityIdControl(unsigned, activity_id *);
__declspec(dllimport) U64 CreateThread(void *, U64, unsigned (*)(void *),
                                      void *, unsigned, unsigned *);
__declspec(dllimport) unsigned WaitForSingleObject(U64, unsigned);
__declspec(dllimport) int GetExitCodeThread(U64, unsigned *);
__declspec(dllimport) int CloseHandle(U64);
__declspec(dllimport) U64 GetStdHandle(unsigned);
__declspec(dllimport) int WriteFile(U64, const void *, unsigned, unsigned *, void *);
__declspec(dllimport) void ExitProcess(unsigned);

enum { get = 1, set, create, swap, create_set };
static const char message[] = "M14_ACTIVITY_ID_PASS\n";
static const char *volatile output = message;
static activity_id child_id;

static int equal(activity_id first, activity_id second)
{
    return first.low == second.low && first.high == second.high;
}

static void check(int condition, unsigned failure)
{
    if (!condition)
        ExitProcess(failure);
}

static unsigned child(void *context)
{
    (void)context;
    activity_id current = { 1, 2 };
    if (EventActivityIdControl(get, &current) || current.low || current.high)
        return 21;
    if (EventActivityIdControl(create_set, &current) || current.low || current.high)
        return 22;
    if (EventActivityIdControl(get, &child_id) || !(child_id.low || child_id.high))
        return 23;
    return 17;
}

void entry(void)
{
    activity_id zero = { 0, 0 }, supplied = { 0x1234, 0x5678 }, current = supplied;
    check(!EventActivityIdControl(get, &current) && equal(current, zero), 1);
    check(!EventActivityIdControl(set, &supplied), 2);
    activity_id generated[128];
    for (unsigned index = 0; index < 128; ++index) {
        check(!EventActivityIdControl(create, &generated[index])
              && !equal(generated[index], zero), 3);
        for (unsigned prior = 0; prior < index; ++prior)
            check(!equal(generated[index], generated[prior]), 4);
    }
    check(!EventActivityIdControl(get, &current) && equal(current, supplied), 5);
    current = generated[0];
    check(!EventActivityIdControl(swap, &current) && equal(current, supplied), 6);
    check(!EventActivityIdControl(get, &current) && equal(current, generated[0]), 7);
    check(!EventActivityIdControl(create_set, &current) && equal(current, generated[0]), 8);
    activity_id parent;
    check(!EventActivityIdControl(get, &parent) && !equal(parent, zero), 9);
    for (unsigned index = 0; index < 128; ++index)
        check(!equal(parent, generated[index]), 10);
    for (unsigned round = 0; round < 2; ++round) {
        U64 thread = CreateThread(0, 0, child, 0, 0, 0);
        unsigned code = 0;
        check(thread && WaitForSingleObject(thread, 5000) == 0
              && GetExitCodeThread(thread, &code) && code == 17 && CloseHandle(thread), 11);
        check(!equal(child_id, parent), 12);
        for (unsigned index = 0; index < 128; ++index)
            check(!equal(child_id, generated[index]), 13);
    }
    current = supplied;
    check(EventActivityIdControl(0, &current) == 87 && equal(current, supplied), 14);
    check(!EventActivityIdControl(get, &current) && equal(current, parent), 15);
    unsigned written = 0;
    check(WriteFile(GetStdHandle((unsigned)-11), output, sizeof(message) - 1, &written, 0)
          && written == sizeof(message) - 1, 16);
    ExitProcess(0);
}
