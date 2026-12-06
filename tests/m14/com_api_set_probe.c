/* Link CoInitializeEx and CoUninitialize through the Windows COM API set. */
typedef void *HANDLE;

__declspec(dllimport) int CoInitializeEx(void *, unsigned);
__declspec(dllimport) void CoUninitialize(void);
__declspec(dllimport) HANDLE GetStdHandle(unsigned);
__declspec(dllimport) int WriteFile(HANDLE, const void *, unsigned, unsigned *, void *);
__declspec(dllimport) void ExitProcess(unsigned);

static const char message[] = "M14_COM_API_SET_PASS\n";
/* Keep a base relocation so the loader can choose the image address. */
static const char *volatile output = message;

void entry(void)
{
    unsigned written = 0;
    if (CoInitializeEx(0, 0) != 0)
        ExitProcess(1);
    if (CoInitializeEx(0, 0) != 1)
        ExitProcess(2);
    if (CoInitializeEx(0, 2) != (int)0x80010106u)
        ExitProcess(3);
    CoUninitialize();
    if (CoInitializeEx(0, 2) != (int)0x80010106u)
        ExitProcess(4);
    CoUninitialize();
    if (CoInitializeEx(0, 2) != 0)
        ExitProcess(5);
    CoUninitialize();
    if (!WriteFile(GetStdHandle((unsigned)-11), output, sizeof(message) - 1, &written, 0)
        || written != sizeof(message) - 1)
        ExitProcess(6);
    ExitProcess(0);
}
