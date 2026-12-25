/* Compile for i686, no CRT. Entry point is never run by file inspection. */
__declspec(dllimport) unsigned __stdcall GetCurrentProcessId(void);
__declspec(dllimport) void __stdcall ExitProcess(unsigned);
volatile unsigned markers[] = { MARK, MARK2, MARK3 };
volatile unsigned * volatile a = &markers[0];
#if SECOND
volatile unsigned * volatile b = &markers[1];
volatile unsigned * volatile c = &markers[2];
volatile unsigned padding[1100];
#endif
void entry(void) {
    unsigned code = *a;
#if SECOND
    padding[1099] = *b + *c;
    code += GetCurrentProcessId();
#endif
    ExitProcess(code);
}

