"""Exercise the production MSI platform reader with OLE property-set fixtures."""
from pathlib import Path
import struct
import subprocess
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[2]
source = (ROOT / "user/windows8/msi_db.c").read_text(encoding="utf-8")
readers = source[source.index("static uint16_t u16db8"):source.index("static void require8")]
parser = source[source.index("static unsigned template_character1412"):
                source.index("static unsigned column_width8")]
directory = source[source.index("static const char alphabet8"):source.index("static unsigned template_character1412")]
runner = r'''
#ifdef _WIN32
#define _CRT_SECURE_NO_WARNINGS
#endif
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <engine/winproduct147.h>
'''
fixture_directory = r'''
#define ENGINE_MSI_PATCH1412
#define FREE8 UINT32_MAX
static uint8_t entries[7][128], membership[1];
static uint8_t *directory8 = entries[0], *root_entries8 = membership;
static unsigned directory_size8 = sizeof(entries);
typedef struct { uint8_t *data; unsigned size; } msi8_blob;
typedef struct { char name[64]; unsigned type; } msi8_column;
typedef struct { unsigned columns; msi8_column column[32]; char name[64]; unsigned rows; msi8_blob data; } msi8_table;
typedef struct { uint32_t present, value[32]; unsigned mask; } msi8_transform_row1412;
typedef struct { const uint8_t *data; unsigned size; } msi8_transform_text1412;
typedef unsigned (*msi8_transform_visit1412)(void*,const msi8_transform_row1412*,
                                             const msi8_transform_text1412[32],unsigned);
typedef struct { char name[32]; } msi8_transform1412;
typedef struct {
    char original_code[39], updated_code[39], upgrade_code[39];
    unsigned original_version[3], updated_version[3];
} msi8_transform_revision1412;
typedef struct {
    const char *product, *upgrade;
    unsigned version[3], language;
} msi8_transform_target1412;
static char *strings8[8192];
static unsigned string_count8;
static uint8_t *summary_data;
static unsigned summary_size;
#define alloc8 malloc
#define free8 free
#define equal8(a,b) (!strcmp((a),(b)))
static msi8_blob chain8(unsigned start, unsigned bytes, unsigned mini) {
    assert(mini && start < sizeof(entries)/sizeof(*entries));
    if (start == 6 || (start == 2 && summary_data)) {
        uint8_t *copy = malloc(summary_size);
        assert(copy);
        memcpy(copy, summary_data, summary_size);
        return (msi8_blob){copy, summary_size};
    }
    return (msi8_blob){entries[start], bytes};
}
static void make_entry(unsigned id, unsigned type, const char *name) {
    uint8_t *entry = entries[id];
    unsigned n = (unsigned)strlen(name);
    memset(entry, 0, 128);
    for (unsigned i = 0; i < n; ++i) entry[i*2] = (uint8_t)name[i];
    entry[64] = (uint8_t)(2*(n+1));
    entry[66] = (uint8_t)type;
    memset(entry+68, 0xff, 12);
    entry[116] = (uint8_t)id;
    entry[120] = 64;
}
static void link_entry(unsigned id, unsigned offset, unsigned target) {
    memset(entries[id]+offset, 0, 4);
    entries[id][offset] = (uint8_t)target;
}
static void require8(int condition, const char *message) {
    if (!condition) { fputs(message, stderr); exit(2); }
}
'''
main = r'''
int main(int argc, char **argv) {
    make_entry(1, 1, "Transform");
    make_entry(2, 2, "SameName");
    make_entry(3, 2, "SameName");
    make_entry(4, 2, "Unlinked");
    link_entry(1, 72, 3);
    link_entry(1, 76, 2);
    make_entry(5, 1, "#Transform");
    make_entry(6, 2, "\005SummaryInformation");
    link_entry(3, 72, 5);
    link_entry(5, 72, 6);
    static const uint8_t clsid[] = {0x86,0x10,0x0c,0,0,0,0,0,0xc0,0,0,0,0,0,0,0x46};
    for (unsigned i = 0; i < 7; ++i) {
        if (i != 0 && i != 1 && i != 5) continue;
        memcpy(entries[i] + 80, clsid, sizeof(clsid));
        if (i) entries[i][80] = 0x82;
    }
    index_entry8(membership, 1, 0);
    assert(msi8_stream("SameName", 0).data == entries[3]);
    assert(!msi8_stream("Unlinked", 0).data);
    assert(msi8_substorage_stream1412("Transform", "SameName", 0).data == entries[2]);
    assert(!msi8_substorage_stream1412("Transform", "Unlinked", 0).data);
    assert(!msi8_substorage_stream1412("Missing", "SameName", 0).data);
    msi8_table schema = {.columns=4,.column={{.type=0x2900},{.type=0x904},{.type=0x104},{.type=0x902}},.name="File"};
    uint8_t records[] = {
        1,4, 1,0,0, 2,0,0, 3,0,0,128, 4,0,0,
        4,0, 1,0,0, 5,0,0,128,
        0,0, 1,0,0,
    };
    msi8_blob rows = {records, sizeof(records)};
    unsigned offset = 0;
    msi8_transform_row1412 row;
    assert(!msi8_transform_row_read1412(&schema, &rows, 3, &offset, &row));
    assert(offset == 15 && row.mask == 1025 && row.present == 15 && row.value[3] == 4);
    assert(!msi8_transform_row_read1412(&schema, &rows, 3, &offset, &row));
    assert(offset == 24 && row.mask == 4 && row.present == 5 && row.value[2] == 0x80000005);
    assert(!msi8_transform_row_read1412(&schema, &rows, 3, &offset, &row));
    assert(row.mask == 0 && row.present == 1 && row.value[0] == 1);
    assert(msi8_transform_row_read1412(&schema, &rows, 3, &offset, &row) == 259);
    offset = 24;
    --rows.size;
    assert(msi8_transform_row_read1412(&schema, &rows, 3, &offset, &row) == 13 && offset == 24);
    uint8_t pool_bytes[] = {0xe4,4,0,128, 3,0,1,0, 0,0,0,0, 2,0,1,0};
    msi8_blob pool = {pool_bytes, sizeof(pool_bytes)}, text = {NULL, 5};
    transform_string1412 index[4] = {0};
    unsigned width, count, codepage;
    assert(!transform_string_index1412(&pool, &text, index, &width, &count, &codepage));
    assert(width == 3 && count == 4 && codepage == 1252);
    assert(index[1].offset == 0 && index[1].length == 3);
    assert(index[2].length == 0 && index[3].offset == 3 && index[3].length == 2);
    text.size = 4;
    assert(transform_string_index1412(&pool, &text, index, &width, &count, &codepage) == 13);
    uint8_t long_pool[] = {0xe4,4,0,0, 0,0,1,0, 1,0,1,0};
    pool = (msi8_blob){long_pool, sizeof(long_pool)};
    text.size = 65537;
    assert(!transform_string_index1412(&pool, &text, index, &width, &count, &codepage));
    assert(width == 2 && count == 2 && index[1].length == 65537);
    msi8_table table = {.columns=2,.column={{.type=0x2900},{.type=0x104}},.name="File"};
    msi8_transform_row1412 change = {.present=3,.value={1,0x80000005},.mask=0x201};
    assert(!msi8_merge_transform_row1412(&table, &change));
    change.value[0] = 2;
    assert(!msi8_merge_transform_row1412(&table, &change));
    assert(table.rows == 2 && table.data.size == 12);
    change.mask = 2;
    change.value[1] = 0x80000017;
    assert(!msi8_merge_transform_row1412(&table, &change));
    assert(u16db8(table.data.data) == 1 && u16db8(table.data.data+2) == 2);
    assert(u32db8(table.data.data+4) == 0x80000005 && u32db8(table.data.data+8) == 0x80000017);
    change.value[0] = 3;
    assert(msi8_merge_transform_row1412(&table, &change) == 1168);
    change = (msi8_transform_row1412){.present=1,.value={1},.mask=0};
    assert(!msi8_merge_transform_row1412(&table, &change));
    assert(table.rows == 1 && table.data.size == 6);
    assert(u16db8(table.data.data) == 2 && u32db8(table.data.data+2) == 0x80000017);
    assert(msi8_merge_transform_row1412(&table, &change) == 1168);
    free(table.data.data);
    table.rows = 0;
    table.data = (msi8_blob){0};
    string_count8 = 1;
    const uint8_t latin[] = {0xe9}, unicode[] = {0xc3,0xa9}, invalid[] = {0xc0,0x80};
    msi8_transform_text1412 mapped[32] = {{latin,sizeof(latin)}};
    change = (msi8_transform_row1412){.present=3,.value={42,0x80000005},.mask=0x201};
    assert(!msi8_merge_transform_text1412(&table, &change, mapped, 1252));
    assert(string_count8 == 2 && u16db8(table.data.data) == 1);
    mapped[0] = (msi8_transform_text1412){unicode,sizeof(unicode)};
    change.mask = 2;
    change.value[1] = 0x80000017;
    assert(!msi8_merge_transform_text1412(&table, &change, mapped, 65001));
    assert(string_count8 == 2 && table.rows == 1 && u32db8(table.data.data+2) == 0x80000017);
    mapped[0] = (msi8_transform_text1412){invalid,sizeof(invalid)};
    assert(msi8_merge_transform_text1412(&table, &change, mapped, 65001) == 13 && string_count8 == 2);
    mapped[0] = (msi8_transform_text1412){(const uint8_t *)"unknown",7};
    assert(msi8_merge_transform_text1412(&table, &change, mapped, 1252) == 1168);
    assert(string_count8 == 2 && table.rows == 1);
    free(table.data.data);
    free(strings8[1]);
    msi8_table added = {.name="PatchPackage"};
    msi8_transform_text1412 catalog[32] = {{(const uint8_t *)"PatchPackage", 12}};
    msi8_transform_row1412 declaration = {.present=1,.mask=0x101};
    assert(!catalog_table1412(&added, &declaration, catalog, 1252) && added.columns == 1);
    added.columns = 0;
    catalog[2] = (msi8_transform_text1412){(const uint8_t *)"PatchId", 7};
    msi8_transform_row1412 column = {.present=15,.mask=0x401,.value={1,0,2,0xa924}};
    assert(!catalog_column1412(&added, &column, catalog, 1252));
    assert(added.columns == 1 && added.column[0].type == 0x2924 &&
           !strcmp(added.column[0].name, "PatchId"));
    catalog[2] = (msi8_transform_text1412){(const uint8_t *)"Media_", 6};
    column.value[1] = 0x8002;
    column.value[3] = 0x8102;
    assert(!catalog_column1412(&added, &column, catalog, 1252));
    assert(added.columns == 2 && added.column[1].type == 0x102 &&
           !strcmp(added.column[1].name, "Media_"));
    assert(catalog_column1412(&added, &column, catalog, 1252) == 13);
    assert(argc == 3 || argc == 4);
    FILE *input = fopen(argv[1], "rb");
    assert(input);
    uint8_t bytes[1024];
    unsigned size = (unsigned)fread(bytes, 1, sizeof(bytes), input);
    assert(feof(input) && fclose(input) == 0);
    if (argc == 4 && !strcmp(argv[3], "--transforms")) {
        summary_data = bytes;
        summary_size = size;
        msi8_transform1412 transforms[2];
        unsigned count = 99;
        unsigned status = msi8_patch_transforms1412(transforms, 2, &count);
        assert(status == strtoul(argv[2], NULL, 10));
        if (status) assert(!count);
        else {
            assert(count == 2);
            assert(!strcmp(transforms[0].name, "Transform"));
            assert(!strcmp(transforms[1].name, "#Transform"));
            assert(msi8_patch_transforms1412(transforms, 1, &count) == 122 && !count);
            entries[5][80] = 0;
            assert(msi8_patch_transforms1412(transforms, 2, &count) == 13 && !count);
        }
        return 0;
    }
    if (argc == 4 && !strcmp(argv[3], "--match")) {
        const msi8_transform_target1412 target = {
            "{23170F69-40C1-2702-2606-000001000000}",
            "{A23B657D-838B-4C9B-8F9D-386E50C1A76B}", {26, 6, 0}, 1033
        };
        unsigned errors = 0;
        unsigned status = transform_match1412(bytes, size, &target, &errors);
        assert(status == strtoul(argv[2], NULL, 10));
        assert(errors == (status ? 0u : 2u));
        make_entry(2, 2, "\005SummaryInformation");
        summary_data = bytes;
        summary_size = size;
        msi8_transform1412 transforms[] = {{"Transform"}, {"#Transform"}};
        unsigned pair = 99;
        assert(msi8_patch_pair1412(transforms, 2, &target, &pair) == status);
        if (!status) {
            assert(pair == 0);
            assert(msi8_patch_pair1412(transforms, 1, &target, &pair) == 13);
            strcpy(transforms[1].name, "#Other");
            assert(msi8_patch_pair1412(transforms, 2, &target, &pair) == 13);
        }
        return 0;
    }
    if (argc == 4 && !strcmp(argv[3], "--revision")) {
        msi8_transform_revision1412 revision = {0};
        unsigned status = transform_revision1412(bytes, size, &revision);
        assert(status == strtoul(argv[2], NULL, 10));
        if (!status) {
            assert(!strcmp(revision.original_code, "{23170F69-40C1-2702-2606-000001000000}"));
            assert(!strcmp(revision.updated_code, revision.original_code));
            assert(!strcmp(revision.upgrade_code, "{A23B657D-838B-4C9B-8F9D-386E50C1A76B}"));
            assert(revision.original_version[0] == 26 && revision.original_version[1] == 6 &&
                   revision.original_version[2] == 0);
            assert(revision.updated_version[0] == 26 && revision.updated_version[1] == 7 &&
                   revision.updated_version[2] == 65535);
        }
        return 0;
    }
    unsigned machine = 0;
    unsigned status = argc == 4 ? patch_target1412(bytes, size, argv[3])
                                : template_machine1412(bytes, size, &machine);
    assert((status ? status : machine) == strtoul(argv[2], NULL, 10));
    return 0;
}
'''


def summary(template, codepage=1252, property_id=7):
    text = (template + "\0").encode("utf-16le" if codepage == 1200 else "ascii")
    header = struct.pack("<HHI16sI16sI", 0xFFFE, 0, 0, bytes(16), 1,
                         bytes.fromhex("e0859ff2f94f6810ab9108002b27b3d9"), 48)
    padded = (len(text) + 3) & ~3
    properties = struct.pack("<10I", 40 + padded, 2, 1, 24, property_id, 32, 2,
                             codepage, 30, len(text))
    return header + properties + text + bytes(padded - len(text))


with TemporaryDirectory() as work:
    code = Path(work) / "msi_template.c"
    binary = code.with_suffix(".exe")
    fixture = code.with_suffix(".bin")
    code.write_text(runner + readers + fixture_directory + directory + parser + main, encoding="utf-8")
    subprocess.run(["clang", "-std=c17", "-Wall", "-Wextra", "-Werror", "-I", str(ROOT / "include"), str(code), "-o", str(binary)], check=True)
    x64 = summary("x64;1033")
    bad_length = bytearray(x64)
    struct.pack_into("<I", bad_length, 84, 0xFFFFFFFF)
    bad_property = bytearray(x64)
    struct.pack_into("<I", bad_property, 68, 0xFFFFFFFC)
    cases = [(x64, 0x8664), (summary("X64 ;0", 1200), 0x8664),
             (summary("Intel;1033"), 0x014c), (summary(" inTEL ;0", 1200), 0x014c),
             (summary("IntelX;0"), 1633), (summary("x64\0x;0"), 1633),
             (summary("Arm64;0"), 1633), (summary("Intel64,x64;0"), 1633),
             (summary(";1033"), 1633), (x64[:-1], 13), (bad_length, 13), (bad_property, 13)]
    for data, expected in cases:
        fixture.write_bytes(data)
        subprocess.run([str(binary), str(fixture), str(expected)], check=True)
    print("MSI platform templates passed for x86, x64, Unicode, foreign platforms and invalid bounds")

    product = "{23170F69-40C1-2702-2606-000001000000}"
    other = "{A23B657D-838B-4C9B-8F9D-386E50C1A76B}"
    patch_cases = [
        (product, 1252, product, 0),
        (other + ";" + product.lower(), 1200, product, 0),
        (other, 1252, product, 1642),
        (product + ";", 1252, product, 13),
        (product + ";bad", 1252, product, 13),
        (product, 1252, "bad", 87),
    ]
    for template, codepage, target, expected in patch_cases:
        fixture.write_bytes(summary(template, codepage))
        subprocess.run([str(binary), str(fixture), str(expected), target], check=True)
    print("MSP product targets passed for ANSI, Unicode, foreign and invalid codes")

    for names, codepage, expected in [
        (":Transform;:#Transform", 1252, 0),
        ("Transform;#Transform", 1200, 0),
        ("Transform;Missing", 1252, 13),
        ("Transform;Transform", 1252, 13),
        ("Transform;#Transform;", 1252, 13),
        ("Transform", 1252, 13),
    ]:
        fixture.write_bytes(summary(names, codepage, property_id=8))
        subprocess.run([str(binary), str(fixture), str(expected), "--transforms"], check=True)
    print("MSP transform order and storage references passed")

    for before, after, codepage, expected in [
        ("26.6.0", "26.7.65535", 1252, 0),
        ("26.6", "26.7.65535.19", 1200, 0),
        ("256.6.0", "26.7.65535", 1252, 13),
        ("26.6.0", "26.7.65536", 1252, 13),
        ("26.6.", "26.7.65535", 1252, 13),
    ]:
        fixture.write_bytes(summary(f"{product}{before} ; {product} {after};{other}",
                                    codepage, property_id=9))
        subprocess.run([str(binary), str(fixture), str(expected), "--revision"], check=True)
    print("MSP transform revision passed for version tuples and product identity")

    def validation_summary(flags, original, language):
        header = summary("x64;1033")[:48]
        values = [struct.pack("<II", 2, 1252)]
        for text in (f"x64;{language}", f"{product}{original};{product}26.7.0;{other}"):
            encoded = (text + "\0").encode("ascii")
            values.append(struct.pack("<II", 30, len(encoded)) + encoded + bytes(-len(encoded) % 4))
        values.append(struct.pack("<II", 3, (flags << 16) | 2))
        offset = 40
        catalog = b""
        for key, value in zip((1, 7, 9, 16), values):
            catalog += struct.pack("<II", key, offset)
            offset += len(value)
        return header + struct.pack("<II", offset, 4) + catalog + b"".join(values)

    for flags, base_version, language, expected in [
        (0x923, "26.6.0", "1033", 0),
        (0x923, "26.6.0", "1043", 1642),
        (0x923, "26.6.1", "1033", 1642),
        (0x063, "26.6.1", "1033", 0),
        (0x423, "26.6.1", "1033", 1642),
        (0x113, "26.6.9", "1033", 0),
        (0x123, "26.6.9", "1033", 1642),
        (0x163, "26.6.1", "1033", 50),
    ]:
        fixture.write_bytes(validation_summary(flags, base_version, language))
        subprocess.run([str(binary), str(fixture), str(expected), "--match"], check=True)
    print("MSP transform validation passed for version and language conditions")
