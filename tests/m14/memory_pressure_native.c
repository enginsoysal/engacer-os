/* Exercise guest physical allocation, refusal, reuse and reclamation. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>

enum { PAGE_BYTES = 4096, BLOCK_BYTES = 16 * 1024 * 1024, BLOCKS = 12 };

static void check(int condition, unsigned code)
{
    if (!condition) ExitProcess(code);
}

static uint64_t available(void)
{
    MEMORYSTATUSEX stats;
    stats.dwLength = sizeof(stats);
    check(GlobalMemoryStatusEx(&stats), 150);
    return stats.ullAvailPhys;
}

static void number(uint64_t value)
{
    char buffer[24];
    unsigned at = sizeof(buffer);
    buffer[--at] = '\n';
    do {
        buffer[--at] = (char)('0' + value % 10);
        value /= 10;
    } while (value);
    DWORD written = 0;
    check(WriteFile(GetStdHandle(STD_ERROR_HANDLE), buffer + at,
                    sizeof(buffer) - at, &written, 0) && written == sizeof(buffer) - at, 151);
}

static unsigned char pattern(unsigned block, unsigned offset)
{
    return (unsigned char)(1 + (block * 31 + offset / PAGE_BYTES) % 251);
}

void entry(void)
{
    volatile unsigned char *blocks[BLOCKS];
    uint64_t before = available();
    unsigned count = 0;
    for (; count < BLOCKS; ++count) {
        blocks[count] = VirtualAlloc(0, BLOCK_BYTES, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
        if (!blocks[count]) break;
        for (unsigned offset = 0; offset < BLOCK_BYTES; offset += PAGE_BYTES) {
            check(blocks[count][offset] == 0, 152);
            blocks[count][offset] = pattern(count, offset);
        }
    }
    check(count >= 2 && count < BLOCKS && GetLastError() == ERROR_NOT_ENOUGH_MEMORY, 153);
    uint64_t under_pressure = available();
    Sleep(600); /* Allow the VM observer to sample while the pages are owned. */
    check(before >= under_pressure + (uint64_t)count * BLOCK_BYTES, 154);
    for (unsigned block = 0; block < count; ++block)
        for (unsigned offset = 0; offset < BLOCK_BYTES; offset += PAGE_BYTES)
            check(blocks[block][offset] == pattern(block, offset), 155);

    void *released = (void *)blocks[count - 1];
    check(VirtualFree(released, 0, MEM_RELEASE), 156);
    check(!VirtualFree(released, 0, MEM_RELEASE) && GetLastError() == ERROR_INVALID_ADDRESS, 157);
    volatile unsigned char *reused = VirtualAlloc(released, BLOCK_BYTES,
        MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    check(reused == released, 158);
    for (unsigned offset = 0; offset < BLOCK_BYTES; offset += PAGE_BYTES)
        check(reused[offset] == 0, 159);
    for (unsigned block = 0; block < count; ++block)
        check(VirtualFree((void *)blocks[block], 0, MEM_RELEASE), 160);
    uint64_t after = available();
    check(after >= under_pressure + (uint64_t)count * BLOCK_BYTES &&
          after + 2 * 1024 * 1024 >= before, 161);

    number(count);
    number(before);
    number(under_pressure);
    number(after);
    static const char marker[] = "M14_MEMORY_PRESSURE_PASS\n";
    DWORD written = 0;
    check(WriteFile(GetStdHandle(STD_ERROR_HANDLE), marker, sizeof(marker) - 1,
                    &written, 0) && written == sizeof(marker) - 1, 162);
    ExitProcess(0);
}
