"""Run the production shutdown detector against bounded, synthetic ACPI tables."""
import ctypes as c
import json
from pathlib import Path
import struct
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from m1 import command, pinned_tools


def compile_detector(work, mutate):
    production = (ROOT / "kernel/desktop/power11.inc").read_text()
    prefix = production.split("static void power_init11", 1)[0]
    if mutate:
        old = 'return "ACPI hardware-reduced sleep is unsupported.";'
        assert prefix.count(old) == 1
        prefix = prefix.replace(old, "return 0;")
    source = work / "detector.c"
    source.write_text(
        '#include <stdint.h>\n'
        'static int memcmp(const void *left,const void *right,unsigned long long n){'
        'const unsigned char *a=left,*b=right;for(;n;--n,++a,++b)if(*a!=*b)return *a-*b;return 0;}\n'
        + prefix +
        '__declspec(dllexport) const char *detect(const os_boot_info_v0 *boot){return power_detect11(boot);}\n',
        encoding="ascii",
    )
    tools = pinned_tools()
    obj, dll = work / "detector.obj", work / "detector.dll"
    command([tools["clang"], "--target=x86_64-pc-windows-msvc", "-O2", "-ffreestanding", "-fno-builtin",
             "-fno-stack-protector", "-I", ROOT / "include", "-c", source, "-o", obj])
    command([tools["lld-link"], "/dll", "/noentry", "/nodefaultlib", "/out:" + str(dll), obj])
    handle = c.CDLL(str(dll))
    handle.detect.argtypes = [c.c_void_p]
    handle.detect.restype = c.c_char_p
    return handle


def table(signature, length):
    data = bytearray(length)
    struct.pack_into("<4sI", data, 0, signature, length)
    return data


def write_table(address, data):
    data[9] = 0
    data[9] = (-sum(data)) & 255
    c.memmove(address, bytes(data), len(data))


def main():
    work = Path(tempfile.mkdtemp(prefix="engacer-2612161-"))
    mutate = "--allow-unsupported" in sys.argv
    dll = compile_detector(work, mutate)
    kernel32 = c.WinDLL("kernel32", use_last_error=True)
    alloc = kernel32.VirtualAlloc
    alloc.argtypes = [c.c_void_p, c.c_size_t, c.c_uint32, c.c_uint32]
    alloc.restype = c.c_void_p
    base = next((address for address in range(0x20000000, 0x70000000, 0x1000000)
                 if alloc(address, 0x14000, 0x3000, 4) == address), None)
    assert base is not None
    boot = bytearray(160)
    root_address, fadt_address, dsdt_address = (base + i * 0x1000 for i in (1, 2, 3))
    checks = {}

    def check(label, expected):
        observed = dll.detect((c.c_char * len(boot)).from_buffer(boot))
        actual = observed.decode() if observed else None
        assert actual == expected, (label, actual, expected)
        checks[label] = actual

    check("missing-root-pointer", "ACPI root pointer missing or invalid.")
    rsdp = bytearray(20)
    struct.pack_into("<8s8xI", rsdp, 0, b"RSD PTR ", root_address)
    rsdp[8] = (-sum(rsdp)) & 255
    c.memmove(base, bytes(rsdp), len(rsdp))
    struct.pack_into("<QQ", boot, 96, base, 20)
    check("missing-root-table", "ACPI root table invalid or outside the mapped range.")
    root = table(b"RSDT", 40)
    struct.pack_into("<I", root, 36, fadt_address)
    write_table(root_address, root)
    check("missing-fadt", "ACPI fixed power table missing or invalid.")
    fadt = table(b"FACP", 116)
    struct.pack_into("<I", fadt, 112, 1 << 20)
    write_table(fadt_address, fadt)
    try:
        check("hardware-reduced", "ACPI hardware-reduced sleep is unsupported.")
    except AssertionError as error:
        if not mutate or error.args[0] != ("hardware-reduced", None, "ACPI hardware-reduced sleep is unsupported."):
            raise
        print(json.dumps({"passed": True, "mutation_detected": "Hardware-reduced ACPI was incorrectly accepted"},
                         indent=2))
        return
    assert not mutate, "The intentionally unsafe ACPI detector passed the unchanged assertion"
    struct.pack_into("<I", fadt, 112, 0)
    write_table(fadt_address, fadt)
    check("wrong-pm1-width", "ACPI PM1 control register size is unsupported.")
    fadt[89] = 2
    write_table(fadt_address, fadt)
    check("missing-pm1-port", "ACPI PM1 control register address is unsupported.")
    struct.pack_into("<I", fadt, 64, 0x604)
    struct.pack_into("<I", fadt, 40, dsdt_address)
    write_table(fadt_address, fadt)
    check("missing-dsdt", "ACPI DSDT missing, invalid or larger than 1 MiB.")
    dsdt = table(b"DSDT", 49)
    write_table(dsdt_address, dsdt)
    check("missing-static-s5", "ACPI DSDT has no supported static S5 package.")
    payload = b"\x08\\_S5_\x12\x06\x02\x0a\x05\x0a\x05"
    dsdt[36:] = payload
    write_table(dsdt_address, dsdt)
    check("valid-s5", None)
    large_dsdt = table(b"DSDT", 65907)
    large_dsdt[-len(payload):] = payload
    write_table(dsdt_address, large_dsdt)
    check("valid-vmware-sized-dsdt", None)
    c.c_uint8.from_address(dsdt_address + 9).value ^= 1
    check("invalid-vmware-sized-checksum", "ACPI DSDT missing, invalid or larger than 1 MiB.")
    oversized_header = table(b"DSDT", 36)
    struct.pack_into("<I", oversized_header, 4, 1024 * 1024 + 1)
    write_table(dsdt_address, oversized_header)
    check("oversized-dsdt", "ACPI DSDT missing, invalid or larger than 1 MiB.")
    release = kernel32.VirtualFree
    release.argtypes = [c.c_void_p, c.c_size_t, c.c_uint32]
    assert release(base, 0, 0x8000)
    print(json.dumps({"passed": True, "scope": "Production detector with synthetic ACPI tables", "cases": checks},
                     indent=2))


if __name__ == "__main__":
    main()
