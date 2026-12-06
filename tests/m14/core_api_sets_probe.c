/* Exercise real registry and resource operations through Windows API sets. */
typedef unsigned long long HANDLE;
typedef unsigned short WCHAR;

__declspec(dllimport) int RegCreateKeyExW(HANDLE, const WCHAR *, unsigned, WCHAR *,
                                         unsigned, unsigned, void *, HANDLE *, unsigned *);
__declspec(dllimport) int RegSetValueExW(HANDLE, const WCHAR *, unsigned, unsigned,
                                        const void *, unsigned);
__declspec(dllimport) int RegQueryValueExW(HANDLE, const WCHAR *, unsigned *, unsigned *,
                                          void *, unsigned *);
__declspec(dllimport) int RegCloseKey(HANDLE);
__declspec(dllimport) int RegDeleteKeyW(HANDLE, const WCHAR *);
__declspec(dllimport) HANDLE FindResourceW(HANDLE, const WCHAR *, const WCHAR *);
__declspec(dllimport) HANDLE LoadResource(HANDLE, HANDLE);
__declspec(dllimport) const unsigned short *LockResource(HANDLE);
__declspec(dllimport) unsigned SizeofResource(HANDLE, HANDLE);
__declspec(dllimport) HANDLE GetStdHandle(unsigned);
__declspec(dllimport) int WriteFile(HANDLE, const void *, unsigned, unsigned *, void *);
__declspec(dllimport) void ExitProcess(unsigned);

static const char message[] = "M14_CORE_API_SETS_PASS\n";
static const char *volatile output = message;

void entry(void)
{
    const WCHAR *raw_type = (const WCHAR *)10;
    HANDLE resource = FindResourceW(0, (const WCHAR *)101, raw_type);
    if (!resource || FindResourceW(0, (const WCHAR *)102, raw_type)
        || SizeofResource(0, resource) != 4)
        ExitProcess(1);
    const unsigned short *resource_data = LockResource(LoadResource(0, resource));
    if (!resource_data || resource_data[0] != 0x4ab3 || resource_data[1] != 0xc951)
        ExitProcess(2);

    const HANDLE user = 0xffffffff80000001ULL;
    const WCHAR *key = L"Software\\EngacerCoreApiSetsProbe1413";
    const WCHAR *name = L"ResourceChecksum";
    HANDLE handle = 0;
    unsigned disposition = 0;
    if (RegCreateKeyExW(user, key, 0, 0, 0, 3, 0, &handle, &disposition))
        ExitProcess(3);
    if (disposition != 1) {
        RegCloseKey(handle);
        ExitProcess(4);
    }
    unsigned expected = (unsigned)resource_data[0] | ((unsigned)resource_data[1] << 16);
    unsigned observed = 0, type = 0, size = sizeof(observed);
    int status = RegSetValueExW(handle, name, 0, 4, &expected, sizeof(expected));
    if (!status)
        status = RegQueryValueExW(handle, name, 0, &type, &observed, &size);
    int close_status = RegCloseKey(handle);
    int delete_status = RegDeleteKeyW(user, key);
    if (status || close_status || delete_status || type != 4
        || size != sizeof(observed) || observed != expected)
        ExitProcess(5);

    unsigned written = 0;
    if (!WriteFile(GetStdHandle((unsigned)-11), output, sizeof(message) - 1, &written, 0)
        || written != sizeof(message) - 1)
        ExitProcess(6);
    ExitProcess(0);
}
