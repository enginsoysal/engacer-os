/* Compare the Windows msvcrt ABI for bounded narrow-string operations. */
#include <stddef.h>
#include <stdint.h>

__declspec(dllimport) int strcpy_s(char *, size_t, const char *);
__declspec(dllimport) int strncpy_s(char *, size_t, const char *, size_t);
__declspec(dllimport) int strcat_s(char *, size_t, const char *);
__declspec(dllimport) int *_errno(void);
__declspec(dllimport) void *GetStdHandle(unsigned);
__declspec(dllimport) int WriteFile(void *, const void *, unsigned, unsigned *, void *);
__declspec(dllimport) __declspec(noreturn) void ExitProcess(unsigned);

static uint32_t random_state = 1413246;
static uint32_t digest = 2166136261u;

static unsigned sample(unsigned limit)
{
    random_state = random_state * 1664525u + 1013904223u;
    return (random_state >> 8) % limit;
}

static void record(unsigned byte)
{
    digest = (digest ^ byte) * 16777619u;
}

void entry(void)
{
    for (unsigned trial = 0; trial < 600; ++trial) {
        char destination[48], source[48];
        unsigned capacity = sample(40), length = sample(47);
        for (unsigned i = 0; i < sizeof(destination); ++i) destination[i] = 'Z';
        for (unsigned i = 0; i < length; ++i) source[i] = (char)('a' + sample(26));
        source[length] = 0;
        if (trial % 7) destination[sample(sizeof(destination))] = 0;
        const char *input = trial % 11 ? source : 0;
        char *output = trial % 23 ? destination : 0;
        size_t count = trial % 4 == 0 ? SIZE_MAX : sample(48);
        int error;
        *_errno() = 123;
        switch (trial % 3) {
        case 0: error = strcpy_s(output, capacity, input); break;
        case 1: error = strncpy_s(output, capacity, input, count); break;
        default: error = strcat_s(output, capacity, input); break;
        }
        record((unsigned)error);
        record((unsigned)*_errno());
        if (!output) continue;
        if (capacity && (error == 0 || error == 80)) {
            for (unsigned i = 0; i < capacity; ++i) {
                record((unsigned char)destination[i]);
                if (!destination[i]) break;
                if (i + 1 == capacity) ExitProcess(163);
            }
        } else if (capacity && destination[0]) {
            ExitProcess(164);
        }
        /* The buffer was initialized with at most one pre-existing NUL. */
        for (unsigned i = capacity; i < sizeof(destination); ++i)
            if (destination[i] != 'Z' && destination[i] != 0) ExitProcess(165);
    }
    static const char digits[] = "0123456789abcdef";
    char line[] = "M14_CRT_STRINGS 00000000\n";
    for (unsigned i = 0; i < 8; ++i)
        line[16 + i] = digits[(digest >> (28 - i * 4)) & 15u];
    unsigned written = 0;
    if (!WriteFile(GetStdHandle((unsigned)-12), line, sizeof(line) - 1, &written, 0) ||
        written != sizeof(line) - 1) ExitProcess(166);
    ExitProcess(0);
}
