/* Exercise ordinal 344 with real common-button windows and return values. */
typedef unsigned long long HANDLE;
typedef unsigned short WCHAR;

__declspec(dllimport) int TaskDialog(HANDLE, HANDLE, const WCHAR *, const WCHAR *,
                                     const WCHAR *, unsigned, const WCHAR *, int *);
__declspec(dllimport) HANDLE CreateThread(void *, HANDLE, unsigned (*)(void *),
                                         void *, unsigned, unsigned *);
__declspec(dllimport) unsigned WaitForSingleObject(HANDLE, unsigned);
__declspec(dllimport) int GetExitCodeThread(HANDLE, unsigned *);
__declspec(dllimport) int CloseHandle(HANDLE);
__declspec(dllimport) void Sleep(unsigned);
__declspec(dllimport) HANDLE GetModuleHandleW(const WCHAR *);
__declspec(dllimport) void *GetProcAddress(HANDLE, const char *);
__declspec(dllimport) HANDLE GetForegroundWindow(void);
__declspec(dllimport) HANDLE GetDlgItem(HANDLE, int);
__declspec(dllimport) int GetWindowTextW(HANDLE, WCHAR *, int);
__declspec(dllimport) int PostMessageW(HANDLE, unsigned, HANDLE, long long);
__declspec(dllimport) HANDLE GetStdHandle(unsigned);
__declspec(dllimport) int WriteFile(HANDLE, const void *, unsigned, unsigned *, void *);
__declspec(dllimport) void ExitProcess(unsigned);

typedef struct {
    const WCHAR *title;
    unsigned flags;
    int button;
} dialog_case;
typedef struct { const WCHAR *label; HANDLE button; } button_search;

static const char message[] = "M14_TASK_DIALOG_PASS\n";
static const char *volatile output = message;

static int equal(const WCHAR *a, const WCHAR *b)
{
    while (*a && *a == *b) {
        ++a;
        ++b;
    }
    return *a == *b;
}

static int find_named_button(HANDLE child,long long value)
{
    button_search *search = (button_search *)value;
    WCHAR label[32];
    if (!GetWindowTextW(child, label, 32) || !equal(label + (label[0] == '&'), search->label))
        return 1;
    search->button = child;
    return 0;
}

static unsigned activate(void *context)
{
    const dialog_case *test = context;
    for (unsigned attempt = 0; attempt < 120; ++attempt) {
        HANDLE dialog = GetForegroundWindow();
        WCHAR title[64];
        if (dialog && GetWindowTextW(dialog, title, 64) && equal(title, test->title)) {
            HANDLE button = GetDlgItem(dialog, test->button);
            WCHAR label[32];
            const WCHAR *expected = test->button == 1 ? L"OK" : L"Retry";
            if (!button || !GetWindowTextW(button, label, 32) || !equal(label, expected)) {
                /* Windows places common buttons under a DirectUI child. */
                typedef int (*enumerate_children)(HANDLE,int (*)(HANDLE,long long),long long);
                enumerate_children enumerate = (enumerate_children)
                    GetProcAddress(GetModuleHandleW(L"user32.dll"), "EnumChildWindows");
                button_search search = { expected, 0 };
                if (enumerate)
                    enumerate(dialog, find_named_button, (long long)&search);
                button = search.button;
            }
            if (button)
                return PostMessageW(button, 0xf5, 0, 0) ? 17 : 18;
        }
        Sleep(25);
    }
    ExitProcess(3);
    return 3;
}

void entry(void)
{
    /* The QEMU harness supplies pointer input itself. On Windows, the nested
       child iterator enables the same binary to drive its own test dialogs. */
    int self_driven = GetProcAddress(GetModuleHandleW(L"user32.dll"), "EnumChildWindows") != 0;
    dialog_case cases[] = {{L"Task dialog default", 0, 1},
                           {L"Task dialog Retry", 1 | 2 | 4 | 8 | 16 | 32, 4}};
    for (unsigned i = 0; i < 2; ++i) {
        HANDLE thread = self_driven ? CreateThread(0, 0, activate, &cases[i], 0, 0) : 0;
        if (self_driven && !thread)
            ExitProcess(2);
        int clicked = 99;
        int result = TaskDialog(0, 0, cases[i].title, L"A native modal dialog",
                                L"Return the ID of the actual button control.",
                                cases[i].flags, 0, &clicked);
        unsigned code = 0;
        if (result || clicked != cases[i].button)
            ExitProcess(4);
        if (thread && (WaitForSingleObject(thread, 5000) != 0 || !GetExitCodeThread(thread, &code)
            || code != 17 || !CloseHandle(thread)))
            ExitProcess(5);
    }
    unsigned written = 0;
    if (!WriteFile(GetStdHandle((unsigned)-11), output, sizeof(message) - 1, &written, 0)
        || written != sizeof(message) - 1)
        ExitProcess(6);
    ExitProcess(0);
}
