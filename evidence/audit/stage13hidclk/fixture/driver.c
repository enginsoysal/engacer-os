#include <engine/windows/wdm1413.h>

__declspec(dllimport) void KeQuerySystemTimePrecise(uint64_t *);
__declspec(dllimport) void *ExAllocatePoolWithTag(unsigned, size_t, uint32_t);
__declspec(dllimport) void *ExAllocatePoolWithQuotaTag(unsigned, size_t, uint32_t);
__declspec(dllimport) void ExFreePoolWithTag(void *, uint32_t);
__declspec(dllimport) uint32_t PoSetPowerState(wdm1413_device_object *, unsigned, uint32_t);
__declspec(dllimport) void IofCompleteRequest(wdm1413_irp *, uint8_t);
__declspec(dllimport) unsigned DbgPrintEx(unsigned, unsigned, const char *, ...);

static unsigned verify(wdm1413_device_object *device) {
    uint64_t before, after;
    KeQuerySystemTimePrecise(&before);
    const uint32_t first_tag = 0x544d3141, second_tag = 0x544d3241;
    volatile uint8_t *first = ExAllocatePoolWithTag(512, 4097, first_tag);
    volatile uint8_t *second = ExAllocatePoolWithQuotaTag(512 | 8, 4097, second_tag);
    if (!first || !second || first == second) return 1;
    first[4096] = 123;
    second[4096] = 234;
    if (first[4096] != 123 || second[4096] != 234) return 2;
    ExFreePoolWithTag((void *)first, first_tag);
    ExFreePoolWithTag((void *)second, second_tag);
    if (ExAllocatePoolWithQuotaTag(512 | 8, 65537, second_tag)) return 3;
    KeQuerySystemTimePrecise(&after);
    DbgPrintEx(0, 0, "CLOCK_UTC %llx %llx\n", before, after);
    if (before < 132223104000000000ull || after <= before) return 4;
    if (PoSetPowerState(device, 1, 1) != 0 ||
        PoSetPowerState(device, 1, 4) != 1 ||
        PoSetPowerState(device, 0, 2) != 0 ||
        PoSetPowerState(device, 1, 1) != 4) return 5;
    return 0;
}

static int32_t dispatch(wdm1413_device_object *device, wdm1413_irp *request) {
    unsigned result = verify(device);
    DbgPrintEx(0, 0, "CLOCK_POOL_VERIFY %u\n", result);
    if (!result) {
        *(uint32_t *)(uintptr_t)request->system_buffer ^= 0x5aa5fe23u;
        request->io_status.information = 4;
    }
    int32_t status = result ? (int32_t)0xc000003eu : 0;
    request->io_status.result.status = status;
    IofCompleteRequest(request, 0);
    return status;
}

int32_t DriverEntry(wdm1413_driver_object *driver, const void *path) {
    (void)path;
    driver->major_function[14] = (uintptr_t)dispatch;
    return 0;
}
void *volatile relocation_anchor = (void *)DriverEntry;
