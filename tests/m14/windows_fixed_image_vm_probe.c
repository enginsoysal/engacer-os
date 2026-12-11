/* Exercise a fixed PE image and the adjacent large reservation arena together. */
typedef unsigned long long U64;

__declspec(dllimport) void *GetModuleHandleW(const unsigned short *);
__declspec(dllimport) void *VirtualAlloc(void *, U64, unsigned, unsigned);
__declspec(dllimport) int VirtualFree(void *, U64, unsigned);
__declspec(dllimport) void ExitProcess(unsigned);
__declspec(dllimport) U64 GetStdHandle(unsigned);
__declspec(dllimport) int WriteFile(U64, const void *, unsigned, unsigned *, void *);

void entry(void)
{
    const U64 bytes = 384ULL * 1024 * 1024;
    void *base = GetModuleHandleW(0);
    if ((U64)base != 0x140000000ULL)
        ExitProcess(21);
    if (VirtualAlloc(base, 4096, 0x2000, 4))
        ExitProcess(22);
    unsigned char *large = VirtualAlloc(0, bytes, 0x2000, 4);
    if (!large)
        ExitProcess(23);
    unsigned char *last = large + bytes - 4096;
    if (VirtualAlloc(large, 4096, 0x1000, 4) != large ||
        VirtualAlloc(last, 4096, 0x1000, 4) != last)
        ExitProcess(24);
    volatile unsigned char *first_byte = large, *last_byte = last + 4095;
    *first_byte = 0x23;
    *last_byte = 0xc7;
    if (*first_byte != 0x23 || *last_byte != 0xc7 || !VirtualFree(large, 0, 0x8000))
        ExitProcess(25);
    static const char message[] = "M14_FIXED_IMAGE_VM_PASS\n";
    unsigned written = 0;
    if (!WriteFile(GetStdHandle((unsigned)-11), message, sizeof(message) - 1, &written, 0)
        || written != sizeof(message) - 1)
        ExitProcess(26);
    ExitProcess(0);
}
