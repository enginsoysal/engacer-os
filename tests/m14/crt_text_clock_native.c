/* CRT clock, C-locale text operations and DBCS path separators. */
#include <stddef.h>
#include <stdint.h>

#define IMPORT __declspec(dllimport)
IMPORT int32_t clock(void);
IMPORT int tolower(int);
IMPORT int islower(int);
IMPORT int isupper(int);
IMPORT int isalpha(int);
IMPORT int isalnum(int);
IMPORT int isxdigit(int);
IMPORT char *_strlwr(char *);
IMPORT char *_strupr(char *);
IMPORT int _stricmp(const char *, const char *);
IMPORT int _strnicoll(const char *, const char *, size_t);
IMPORT int strcoll(const char *, const char *);
IMPORT size_t strcspn(const char *, const char *);
IMPORT int _setmbcp(int);
IMPORT int _splitpath_s(const char *, char *, size_t, char *, size_t, char *, size_t, char *, size_t);
IMPORT void Sleep(unsigned);
IMPORT uint64_t GetTickCount64(void);
IMPORT void *GetStdHandle(unsigned);
IMPORT int WriteFile(void *, const void *, unsigned, unsigned *, void *);
IMPORT __declspec(noreturn) void ExitProcess(unsigned);

static void check(int condition, unsigned code)
{
    if (!condition) ExitProcess(code);
}

static uint32_t digest = 2166136261u;
static void record(unsigned byte)
{
    digest = (digest ^ byte) * UINT32_C(16777619);
}

void entry(void)
{
    int32_t start = clock();
    uint64_t ticks = GetTickCount64();
    Sleep(180);
    int32_t finish = clock();
    uint64_t elapsed = GetTickCount64() - ticks;
    check(start >= 0 && finish >= start && elapsed >= 150 && elapsed < 4000, 170);
    uint64_t measured = (uint64_t)(finish - start);
    check(measured >= 150 && measured < 4000 &&
          elapsed <= measured + 50 && measured <= elapsed + 50, 171);

    for (int c = -1; c < 256; ++c) {
        record((unsigned)tolower(c));
        record((unsigned)islower(c));
        record((unsigned)isupper(c));
        record((unsigned)isalpha(c));
        record((unsigned)isalnum(c));
        record((unsigned)isxdigit(c));
    }
    char mixed[] = "AbZ0";
    check(_strlwr(mixed) == mixed && mixed[0] == 'a' && mixed[2] == 'z', 172);
    check(_strupr(mixed) == mixed && mixed[0] == 'A' && mixed[1] == 'B', 173);
    check(_stricmp("Bc", "bC") == 0 && _stricmp("a", "Z") == -25, 174);
    check(_strnicoll("Abz", "aBa", 2) == 0 && _strnicoll("Abz", "aBa", 3) == 25, 175);
    check(strcoll("A", "z") < 0 && strcspn("abc.def", "/.") == 3, 176);

    static const char path[] = {'C', ':', '\\', (char)0x81, '\\', 'x', '.', 'b', 0};
    char drive[4], directory[16], filename[16], extension[8];
    check(_setmbcp(932) == 0 &&
          _splitpath_s(path, drive, sizeof(drive), directory, sizeof(directory),
                       filename, sizeof(filename), extension, sizeof(extension)) == 0, 177);
    check(drive[0] == 'C' && drive[1] == ':' && !drive[2] &&
          directory[0] == '\\' && !directory[1] &&
          (unsigned char)filename[0] == 0x81 && filename[1] == '\\' && filename[2] == 'x' &&
          !filename[3] && extension[0] == '.' && extension[1] == 'b' && !extension[2], 178);

    static const char hex[] = "0123456789abcdef";
    char line[] = "M14_CRT_TEXT_CLOCK 00000000\n";
    for (unsigned i = 0; i < 8; ++i)
        line[19 + i] = hex[(digest >> (28 - i * 4)) & 15u];
    unsigned written = 0;
    check(WriteFile(GetStdHandle((unsigned)-12), line, sizeof(line) - 1, &written, 0) &&
          written == sizeof(line) - 1, 179);
    ExitProcess(0);
}
