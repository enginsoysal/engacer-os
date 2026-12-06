/* Native memory DC selection, bitmap ownership, pixel blits and readback. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

static void check(int condition, unsigned code)
{
    if (!condition) ExitProcess(code);
}

void entry(void)
{
    HDC source = CreateCompatibleDC(0);
    HDC destination = CreateCompatibleDC(source);
    check(source && destination, 105);
#ifdef CHECK_FONT_CREATION
    HFONT font = CreateFontW(-21, 0, 0, 0, FW_NORMAL, FALSE, TRUE, FALSE,
                             DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                             DEFAULT_QUALITY, DEFAULT_PITCH, L"Arial");
    LOGFONTW logical;
    check(font && GetObjectW(font, sizeof(logical), &logical) == sizeof(logical) &&
          logical.lfHeight == -21 && logical.lfWeight == FW_NORMAL && logical.lfUnderline, 118);
    HGDIOBJ initial_font = SelectObject(source, font);
    SIZE metrics;
    check(initial_font && GetTextExtentPoint32W(source, L"Bounded GDI text", 16, &metrics) &&
          metrics.cx > 0 && metrics.cy > 0, 119);
    check(SelectObject(source, initial_font) && DeleteObject(font), 120);
#endif
    const DWORD pixels[] = {0xff43281a, 0xffc7a359, 0xff11ce86, 0xffae0975};
    HBITMAP input = CreateBitmap(2, 2, 1, 32, pixels);
#ifdef CHECK_CLIP_EXCLUSION
    const DWORD initial_pixels[] = {
        0xff0122bb, 0xff0122bb, 0xff0122bb, 0xff0122bb,
        0xff0122bb, 0xff0122bb, 0xff0122bb, 0xff0122bb,
        0xff0122bb, 0xff0122bb, 0xff0122bb, 0xff0122bb,
    };
    HBITMAP output = CreateBitmap(4, 3, 1, 32, initial_pixels);
#else
    HBITMAP output = CreateBitmap(4, 3, 1, 32, 0);
#endif
    check(input && output, 106);
    HGDIOBJ original_source = SelectObject(source, input);
    HGDIOBJ original_dest = SelectObject(destination, output);
    check(original_source && original_dest && !SelectObject(destination, input), 107);
    BITMAPINFO info = {0};
    info.bmiHeader.biSize = sizeof(info.bmiHeader);
    check(GetDIBits(source, input, 0, 2, 0, &info, DIB_RGB_COLORS) == 1 &&
          info.bmiHeader.biWidth == 2 && info.bmiHeader.biHeight == 2 &&
          info.bmiHeader.biPlanes == 1 && info.bmiHeader.biBitCount == 32 &&
          info.bmiHeader.biSizeImage == 16, 108);
#ifdef CHECK_CLIP_EXCLUSION
    RECT bounds;
    check(ExcludeClipRect(destination, 2, 1, 3, 2) == COMPLEXREGION, 134);
    check(GetClipBox(destination, &bounds) == COMPLEXREGION &&
          bounds.left == 0 && bounds.top == 0 && bounds.right == 4 && bounds.bottom == 3, 135);
#endif
    check(BitBlt(destination, 1, 1, 2, 2, source, 0, 0, SRCCOPY), 109);
    info.bmiHeader.biWidth = 4;
    info.bmiHeader.biHeight = -3;
    info.bmiHeader.biCompression = BI_RGB;
    DWORD capture[13] = {0};
    capture[12] = 0xabcdef98;
    check(GetDIBits(destination, output, 0, 3, capture, &info, DIB_RGB_COLORS) == 3, 110);
    for (unsigned y = 0; y < 2; ++y)
        for (unsigned x = 0; x < 2; ++x) {
            DWORD expected = pixels[y * 2 + x];
#ifdef CHECK_CLIP_EXCLUSION
            if (x == 1 && y == 0) expected = initial_pixels[6];
#endif
            check((capture[(y + 1) * 4 + x + 1] & 0x00ffffff) ==
                  (expected & 0x00ffffff), 111);
        }
    check(capture[12] == 0xabcdef98, 112);
    check(DeleteObject(input), 113);
    check(SelectObject(source, original_source) == original_source, 116);
    check(!DeleteObject(input), 117);
    check((DWORD)(ULONG_PTR)SelectObject(destination, original_dest) == (DWORD)(ULONG_PTR)output &&
          DeleteObject(output) && DeleteDC(destination) && DeleteDC(source), 114);
    static const char message[] = "M14_GDI_MEMORY_PASS\n";
    DWORD written = 0;
    check(WriteFile(GetStdHandle(STD_ERROR_HANDLE), message, sizeof(message) - 1, &written, 0) &&
          written == sizeof(message) - 1, 115);
    ExitProcess(0);
}
