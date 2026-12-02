typedef unsigned long long Handle;

__declspec(dllimport) Handle CreateFileW(const __WCHAR_TYPE__ *, unsigned, unsigned,
                                         void *, unsigned, unsigned, Handle);
__declspec(dllimport) int CloseHandle(Handle);
__declspec(dllimport) void ExitProcess(unsigned);
#ifdef WAIT_FOR_CANCEL
__declspec(dllimport) void Sleep(unsigned);
#endif

void entry(void)
{
    Handle file = CreateFileW(L"C:\\restart.txt",
                              0x40000000, 0, 0, 2, 0x80, 0);
    if (file == ~0ull || !CloseHandle(file))
        ExitProcess(1);
#ifdef WAIT_FOR_CANCEL
    Sleep(300000);
    ExitProcess(2);
#else
    ExitProcess(3010);
#endif
}
