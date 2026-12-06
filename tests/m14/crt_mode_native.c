/* Verify that changing a CRT descriptor mode changes bytes on disk. */
#include <stdint.h>

typedef struct crt_file FILE;
#define IMPORT __declspec(dllimport)
IMPORT FILE *fopen(const char *, const char *);
IMPORT int fclose(FILE *);
IMPORT int fputs(const char *, FILE *);
IMPORT int fgetc(FILE *);
IMPORT int fflush(FILE *);
IMPORT int _fileno(FILE *);
IMPORT int _setmode(int, int);
IMPORT int *_errno(void);
IMPORT void *GetStdHandle(unsigned);
IMPORT int WriteFile(void *, const void *, unsigned, unsigned *, void *);
IMPORT __declspec(noreturn) void ExitProcess(unsigned);

static void check(int condition, unsigned code)
{
    if (!condition) ExitProcess(code);
}

void entry(void)
{
    enum { text_mode = 0x4000, binary_mode = 0x8000 };
    static const char name[] = "engacer-crt-mode-1413-6dd7.txt";
    static const char expected[] = "alpha\r\nbeta\ngamma\r\n";
    FILE *stream = fopen(name, "wt");
    check(stream != 0, 192);
    int descriptor = _fileno(stream);
    check(descriptor >= 3, 193);
    check(fputs("alpha\n", stream) >= 0 && fflush(stream) == 0, 194);
    check(_setmode(descriptor, binary_mode) == text_mode, 195);
    check(fputs("beta\n", stream) >= 0 && fflush(stream) == 0, 196);
    check(_setmode(descriptor, text_mode) == binary_mode, 197);
    check(_setmode(descriptor, 7) == -1 && *_errno() == 22, 198);
    check(fputs("gamma\n", stream) >= 0 && fclose(stream) == 0, 199);

    stream = fopen(name, "rb");
    check(stream != 0, 200);
    for (unsigned index = 0; index < sizeof(expected) - 1; ++index)
        check(fgetc(stream) == expected[index], 201);
    check(fgetc(stream) == -1 && fclose(stream) == 0, 202);
    int previous = _setmode(1, binary_mode);
    check(previous == text_mode || previous == binary_mode, 203);
    check(_setmode(1, previous) == binary_mode, 204);

    static const char marker[] = "M14_CRT_MODE_PASS\n";
    unsigned written = 0;
    check(WriteFile(GetStdHandle((unsigned)-12), marker, sizeof(marker) - 1,
                    &written, 0) && written == sizeof(marker) - 1, 205);
    ExitProcess(0);
}
