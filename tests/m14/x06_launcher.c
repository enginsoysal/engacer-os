/* A stream must reject formatting without pretending to apply a color. */
#define entry run_child
#include "original_sqldiff_launcher.c"
#undef entry

__declspec(dllimport) handle GetStdHandle(int);
__declspec(dllimport) int SetConsoleTextAttribute(handle, unsigned short);

void entry(void) {
    if (SetConsoleTextAttribute(0, 4) || GetLastError() != 6)
        ExitProcess(0x90001);
    if (SetConsoleTextAttribute(GetStdHandle(-12), 4) || GetLastError() != 50)
        ExitProcess(0x90002);
    run_child();
}
