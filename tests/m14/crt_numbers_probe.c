/* Verify MSVCRT results through static imports and an application comparator. */
typedef unsigned long long U64;
typedef long long I64;
int _fltused;

__declspec(dllimport) I64 _atoi64(const char *);
__declspec(dllimport) void qsort(void *, U64, U64, int (*)(const void *, const void *));
__declspec(dllimport) int *_errno(void);
__declspec(dllimport) int _finite(double);
__declspec(dllimport) float sqrtf(float);
__declspec(dllimport) U64 GetStdHandle(unsigned);
__declspec(dllimport) int WriteFile(U64, const void *, unsigned, unsigned *, void *);
__declspec(dllimport) void ExitProcess(unsigned);

typedef struct {
    unsigned key, index, proof;
} record;

static const char message[] = "M14_CRT_NUMBERS_PASS\n";
static const char *volatile output = message;

static void check(int condition, unsigned failure)
{
    if (!condition)
        ExitProcess(failure);
}

static int ascending(const void *first, const void *second)
{
    unsigned a = ((const record *)first)->key;
    unsigned b = ((const record *)second)->key;
    return (a > b) - (a < b);
}

static int descending(const void *first, const void *second)
{
    return ascending(second, first);
}

static void verify_sort(int reverse)
{
    enum { count = 97 };
    record samples[count];
    unsigned char seen[count];
    unsigned seed = 0xff019afdu;
    for (unsigned index = 0; index < count; ++index) {
        seed = seed * 1664525u + 1013904223u;
        samples[index].key = (seed >> 24) % 17;
        samples[index].index = index;
        samples[index].proof = samples[index].key * 1237 + index * 941;
        seen[index] = 0;
    }
    qsort(samples, count, sizeof(record), reverse ? descending : ascending);
    for (unsigned index = 0; index < count; ++index) {
        const record *item = &samples[index];
        check(item->index < count && !seen[item->index], 1);
        seen[item->index] = 1;
        check(item->proof == item->key * 1237 + item->index * 941, 2);
        if (index)
            check((reverse ? descending : ascending)(item - 1, item) <= 0, 3);
    }
}

void entry(void)
{
    const I64 maximum = 9223372036854775807LL;
    const I64 minimum = -9223372036854775807LL - 1;
    verify_sort(0);
    verify_sort(1);
    *_errno() = 123;
    check(_atoi64(" \v\t-2077rest") == -2077 && _atoi64("text") == 0
          && _atoi64("9223372036854775807") == maximum
          && _atoi64("-9223372036854775808") == minimum && *_errno() == 123, 4);
    check(_atoi64("9223372036854775808") == maximum && *_errno() == 34, 5);
    *_errno() = 123;
    check(_atoi64("-9223372036854775809") == minimum && *_errno() == 34, 6);

    union { U64 bits; double value; } infinity = {.bits = 0x7ff0000000000000ULL},
        nan = {.bits = 0x7ff8000000000001ULL};
    union { unsigned bits; float value; } minus_zero = {.bits = 0x80000000u}, root;
    check(_finite(-0.0) && _finite(123.25) && !_finite(infinity.value)
          && !_finite(-infinity.value) && !_finite(nan.value), 7);
    *_errno() = 123;
    for (unsigned n = 1; n < 128; ++n)
        check(sqrtf((float)(n * n)) == (float)n, 8);
    root.value = sqrtf(minus_zero.value);
    check(root.bits == minus_zero.bits && *_errno() == 123, 9);
    check(!_finite(sqrtf(-4.0f)) && *_errno() == 33, 10);
    unsigned written = 0;
    check(WriteFile(GetStdHandle((unsigned)-11), output, sizeof(message) - 1, &written, 0)
          && written == sizeof(message) - 1, 11);
    ExitProcess(0);
}
