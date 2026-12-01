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
main = r'''
int main(int argc, char **argv) {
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
    code.write_text(runner + readers + parser + main, encoding="utf-8")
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
