"""Exercise the production MSI platform reader with OLE property-set fixtures."""
from pathlib import Path
import struct
import subprocess
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[2]
source = (ROOT / "user/windows8/msi_db.c").read_text(encoding="utf-8")
readers = source[source.index("static uint16_t u16db8"):source.index("static void require8")]
parser = source[source.index("static unsigned template_character1412"):
                source.index("unsigned msi8_package_x641412")]
directory = source[source.index("static unsigned root_entry8"):source.index("msi8_blob msi8_stream")]
runner = r'''
#ifdef _WIN32
#define _CRT_SECURE_NO_WARNINGS
#endif
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
'''
fixture_directory = r'''
#define FREE8 UINT32_MAX
static uint8_t entries[5][128], membership[1];
static uint8_t *directory8 = entries[0], *root_entries8 = membership;
static unsigned directory_size8 = sizeof(entries);
static void require8(int condition, const char *message) {
    if (!condition) { fputs(message, stderr); exit(2); }
}
'''
main = r'''
int main(int argc, char **argv) {
    memset(entries, 0xff, sizeof(entries));
    entries[1][66] = 1;
    entries[1][72] = 3;
    entries[1][73] = entries[1][74] = entries[1][75] = 0;
    entries[1][76] = 2;
    entries[1][77] = entries[1][78] = entries[1][79] = 0;
    entries[2][66] = entries[3][66] = entries[4][66] = 2;
    index_root_entry8(1, 0);
    assert(root_entry8(1) && root_entry8(3));
    assert(!root_entry8(2) && !root_entry8(4));
    assert(argc == 3);
    FILE *input = fopen(argv[1], "rb");
    assert(input);
    uint8_t bytes[1024];
    unsigned size = (unsigned)fread(bytes, 1, sizeof(bytes), input);
    assert(feof(input) && fclose(input) == 0);
    assert(template_x641412(bytes, size) == strtoul(argv[2], NULL, 10));
    return 0;
}
'''


def summary(template, codepage=1252):
    text = (template + "\0").encode("utf-16le" if codepage == 1200 else "ascii")
    header = struct.pack("<HHI16sI16sI", 0xFFFE, 0, 0, bytes(16), 1,
                         bytes.fromhex("e0859ff2f94f6810ab9108002b27b3d9"), 48)
    padded = (len(text) + 3) & ~3
    properties = struct.pack("<10I", 40 + padded, 2, 1, 24, 7, 32, 2,
                             codepage, 30, len(text))
    return header + properties + text + bytes(padded - len(text))


with TemporaryDirectory() as work:
    code = Path(work) / "msi_template.c"
    binary = code.with_suffix(".exe")
    fixture = code.with_suffix(".bin")
    code.write_text(runner + readers + parser + fixture_directory + directory + main, encoding="utf-8")
    subprocess.run(["clang", "-std=c17", "-Wall", "-Wextra", "-Werror", str(code), "-o", str(binary)], check=True)
    x64 = summary("x64;1033")
    bad_length = bytearray(x64)
    struct.pack_into("<I", bad_length, 84, 0xFFFFFFFF)
    bad_property = bytearray(x64)
    struct.pack_into("<I", bad_property, 68, 0xFFFFFFFC)
    cases = [(x64, 0), (summary("X64 ;0", 1200), 0), (summary("Intel;1033"), 1633),
             (summary("Arm64;0"), 1633), (summary("Intel64,x64;0"), 1633),
             (summary(";1033"), 1633), (x64[:-1], 13), (bad_length, 13), (bad_property, 13)]
    for data, expected in cases:
        fixture.write_bytes(data)
        subprocess.run([str(binary), str(fixture), str(expected)], check=True)
    print("MSI platform templates passed for x64, Unicode, foreign platforms and invalid bounds")
