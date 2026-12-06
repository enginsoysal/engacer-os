/* Host adapter for testing the Engacer formatter against native MSVCRT. */
#include <stddef.h>
#include <stdint.h>
#include <string.h>

typedef uint16_t WCHAR;
#define MS
static int format_errno;
static int *f__errno(void) { return &format_errno; }
static void last8(unsigned value) { (void)value; }
static unsigned len8(const char *value) { return (unsigned)strlen(value); }
static unsigned wlen8(const WCHAR *value)
{
    unsigned length = 0;
    while (value[length]) ++length;
    return length;
}
#include "../../user/windows8/codepage147.inc"
#include "../../user/windows8/crt-wide-format1413.inc"

__declspec(dllexport)
int format_wide(WCHAR *buffer, size_t count, const WCHAR *pattern, const uint64_t *args)
{
    return f__vsnwprintf(buffer, count, pattern, args);
}
