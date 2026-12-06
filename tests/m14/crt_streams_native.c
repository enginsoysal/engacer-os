/* CRT streams against an owned scratch file in the process working directory. */
#include <stdint.h>

typedef struct crt_file FILE;
#define IMPORT __declspec(dllimport)
IMPORT FILE *fopen(const char *, const char *);
IMPORT int fclose(FILE *);
IMPORT char *fgets(char *, int, FILE *);
IMPORT int fputs(const char *, FILE *);
IMPORT int fputc(int, FILE *);
IMPORT int fgetc(FILE *);
IMPORT int fflush(FILE *);
IMPORT int _fileno(FILE *);
IMPORT intptr_t _get_osfhandle(int);
IMPORT int *_errno(void);
IMPORT void *GetStdHandle(unsigned);
IMPORT unsigned GetFileType(void *);
IMPORT int WriteFile(void *, const void *, unsigned, unsigned *, void *);
IMPORT __declspec(noreturn) void ExitProcess(unsigned);

static void check(int condition, unsigned code)
{
    if (!condition) ExitProcess(code);
}

static int equal(const char *left, const char *right)
{
    while (*left && *left == *right) { ++left; ++right; }
    return *left == *right;
}

void entry(void)
{
    static const char name[] = "engacer-crt-stream-1413-7d2f.txt";
    FILE *stream = fopen("engacer-crt-stream-missing-a56f.txt", "rb");
    check(!stream && *_errno() == 2, 180);
    stream = fopen(name, "wt");
    check(stream != 0, 181);
    int descriptor = _fileno(stream);
    intptr_t handle = _get_osfhandle(descriptor);
    check(descriptor >= 3 && handle != -1 && GetFileType((void *)handle) == 1, 182);
    check(fputs("alpha\n", stream) >= 0 && fputc(26, stream) == 26, 183);
    check(fputs("omega\n", stream) >= 0 && fflush(stream) == 0 && fclose(stream) == 0, 184);

    stream = fopen(name, "ab");
    check(stream && fputs("tail", stream) >= 0 && fclose(stream) == 0, 185);
    stream = fopen(name, "rb");
    char line[20];
    check(stream && fgets(line, sizeof(line), stream) == line && equal(line, "alpha\r\n"), 186);
    check(fgetc(stream) == 26 && fgets(line, sizeof(line), stream) == line &&
          equal(line, "omega\r\n"), 187);
    check(fgets(line, sizeof(line), stream) == line && equal(line, "tail") &&
          !fgets(line, sizeof(line), stream) && fclose(stream) == 0, 188);

    stream = fopen(name, "rt");
    check(stream && fgets(line, sizeof(line), stream) == line && equal(line, "alpha\n"), 189);
    check(!fgets(line, sizeof(line), stream) && fgetc(stream) == -1 && fclose(stream) == 0, 190);
    static const char marker[] = "M14_CRT_NATIVE_STREAMS_PASS\n";
    unsigned written = 0;
    check(WriteFile(GetStdHandle((unsigned)-12), marker, sizeof(marker) - 1, &written, 0) &&
          written == sizeof(marker) - 1, 191);
    ExitProcess(0);
}
