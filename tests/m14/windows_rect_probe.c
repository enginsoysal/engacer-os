/* Reference test for Win32 RECT field writes and signed translation. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <limits.h>

static void check(int condition, unsigned code)
{
    if (!condition) ExitProcess(code);
}

#ifdef CHECK_MONITOR_GEOMETRY
static unsigned monitor_calls;
static HDC expected_dc;
static BOOL CALLBACK observe_monitor(HMONITOR monitor,HDC dc,LPRECT rectangle,LPARAM data)
{
    ++monitor_calls;
    check(monitor && !!dc == !!expected_dc && data == 0x1234567887654321LL, 97);
    check(rectangle->left == 10 && rectangle->top == 12 &&
          rectangle->right == 25 && rectangle->bottom == 31, 98);
    return FALSE;
}

static void check_monitor_geometry(void)
{
    RECT a = {3, 5, 37, 61};
    RECT b = {17, -11, 58, 42};
    check(IntersectRect(&a, &a, &b) && a.left == 17 && a.top == 5 &&
          a.right == 37 && a.bottom == 42, 99);
    b.left = 37;
    check(!IntersectRect(&a, &a, &b) && !a.left && !a.top && !a.right && !a.bottom, 100);
    RECT ansi, wide;
    check(SystemParametersInfoA(SPI_GETWORKAREA, 0, &ansi, 0) &&
          SystemParametersInfoW(SPI_GETWORKAREA, 0, &wide, 0) &&
          ansi.left == wide.left && ansi.top == wide.top &&
          ansi.right == wide.right && ansi.bottom == wide.bottom &&
          ansi.right > ansi.left && ansi.bottom > ansi.top, 101);
    RECT clip = {10, 12, 25, 31};
    check(!EnumDisplayMonitors(0, &clip, observe_monitor, 0x1234567887654321LL) &&
          monitor_calls == 1, 102);
    expected_dc = GetDC(0);
    check(expected_dc && !EnumDisplayMonitors(expected_dc, &clip, observe_monitor,
                                               0x1234567887654321LL) &&
          monitor_calls == 2 && ReleaseDC(0, expected_dc), 104);
    SetRectEmpty(&clip);
    check(EnumDisplayMonitors(0, &clip, observe_monitor, 0) && monitor_calls == 2, 103);
}
#endif

void entry(void)
{
    struct {
        DWORD before;
        RECT rect;
        DWORD after;
    } value = {0x1493aaa1, {-29, 61, 55, 85}, 0x85ecaaa2};
    check(OffsetRect(&value.rect, 17, -83) &&
          value.rect.left == -12 && value.rect.top == -22 &&
          value.rect.right == 72 && value.rect.bottom == 2, 90);
    check(SetRectEmpty(&value.rect) &&
          !value.rect.left && !value.rect.top && !value.rect.right && !value.rect.bottom, 91);
    check(OffsetRect(&value.rect, -31, -59) &&
          value.rect.left == -31 && value.rect.top == -59 &&
          value.rect.right == -31 && value.rect.bottom == -59, 92);
    check(SetRect(&value.rect, LONG_MAX, LONG_MIN, LONG_MAX - 1, LONG_MIN + 1) &&
          OffsetRect(&value.rect, 2, -2) &&
          value.rect.left == LONG_MIN + 1 && value.rect.top == LONG_MAX - 1 &&
          value.rect.right == LONG_MIN && value.rect.bottom == LONG_MAX, 93);
    check(value.before == 0x1493aaa1 && value.after == 0x85ecaaa2, 94);
    check(!SetRectEmpty(0) && !OffsetRect(0, 1, 1), 95);
#ifdef CHECK_MONITOR_GEOMETRY
    check_monitor_geometry();
#endif
    static const char message[] = "M14_RECT_OPERATIONS_PASS\n";
    DWORD written = 0;
    check(WriteFile(GetStdHandle(STD_ERROR_HANDLE), message, sizeof(message) - 1, &written, 0) &&
          written == sizeof(message) - 1, 96);
    ExitProcess(0);
}
