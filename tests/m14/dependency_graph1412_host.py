"""Run the production dependency-graph traversal against an app-local fixture."""
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[2]
source = (ROOT / "user/windows8/dependencies1411.inc").read_text(encoding="utf-8")
limits = source[source.index("#define DEPTH1411"):source.index("static int dependency_read1411")]
parse = source[source.index("static unsigned dependency_spec1411"):source.index("static void dependency_failure1412")]
graph = source[source.index("static unsigned dependency_sidecar1411"):]
fixture = r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#define alloc8 malloc
#define free8 free
#include <string.h>
#ifdef _WIN32
#define strcasecmp _stricmp
#else
#include <strings.h>
#endif

#define W8_SYS_FILE_OP143 1
#define APP "/App"
typedef struct { unsigned kind, size; } w8_file_info;
static const char *root_sidecar, *left_sidecar, *right_sidecar;
static const char *opened;
static unsigned failures, opened_sidecars, split_folders, resolutions;
static const char *sidecar(const char *path) {
    if (!strcmp(path, APP "/start.exe.deps")) return root_sidecar;
    if (!strcmp(path, APP "/a.dll.deps") || !strcmp(path, APP "/System/System32/a.dll.deps")) return left_sidecar;
    if (!strcmp(path, APP "/b.dll.deps") || !strcmp(path, APP "/System/System32/b.dll.deps")) return right_sidecar;
    return NULL;
}
static int64_t sys8(unsigned call, unsigned a, unsigned op, uintptr_t path, uintptr_t output, unsigned b) {
    assert(call == W8_SYS_FILE_OP143 && !a && op == 15 && !b);
    const char *text = sidecar((const char *)path);
    if (!text) return -2;
    *(w8_file_info *)output = (w8_file_info){1, (unsigned)strlen(text)};
    return 0;
}
static int open8(const char *path, unsigned access) {
    assert(!access);
    opened = sidecar(path);
    if (!opened) return -1;
    ++opened_sidecars;
    return 1;
}
static int read8(int file, void *out, unsigned size) {
    assert(file == 1 && opened && size == strlen(opened));
    memcpy(out, opened, size);
    return (int)size;
}
static int close8(int file) { assert(file == 1); return 0; }
static unsigned len8(const char *text) { return (unsigned)strlen(text); }
static int case8(const char *left, const char *right) { return strcasecmp(left, right); }
static void copy8(char *out, const char *text, unsigned capacity) { snprintf(out, capacity, "%s", text); }
static void append8(char *out, const char *text, unsigned capacity) {
    unsigned n = len8(out);
    copy8(out + n, text, capacity - n);
}
static const char *basename141(const char *path) { return strrchr(path, '/') + 1; }
static unsigned leaf141(const char *name) { return *name && *name != '.' && len8(name) < 96; }
static unsigned candidate141(const char *directory, const char *leaf, char out[256]) {
    if (!strcmp(leaf, "missing.dll")) return 0;
    if (split_folders && !strcmp(directory, APP) && !strcmp(leaf, "b.dll")) return 0;
    snprintf(out, 256, "%s/%s", directory, leaf);
    return 1;
}
static unsigned system_candidate141(const char *leaf, char out[256], unsigned *missing) {
    unsigned found = split_folders && !strcmp(leaf, "b.dll") && candidate141(APP "/System/System32", leaf, out);
    if (missing) *missing = !found;
    return found;
}
static unsigned dependency_path_owned141(const char *path) { return !strncmp(path, APP "/", sizeof(APP)); }
static unsigned dependency_version1411(const char *path, unsigned machine, const unsigned expected[4]) {
    assert(dependency_path_owned141(path) && (machine == 0x8664 || machine == 0x14c));
    return expected[0] == 1 && expected[1] == 2 && expected[2] == 3 && expected[3] == 4 ? 0 : 1150;
}
static void dependency_failure1412(const char *image, const char *leaf, unsigned machine,
                                    const unsigned expected[4], unsigned error) {
    assert(image && leaf && machine && expected && error);
    ++failures;
}
static void dependency_resolution1412(const char *leaf, unsigned machine, const unsigned expected[4]) {
    assert(leaf && machine && expected[0] == 1);
    ++resolutions;
}
'''
checks = r'''
static unsigned verify_flags(unsigned flags) {
    opened_sidecars = failures = resolutions = 0;
    return dependency_check1412(APP "/start.exe", flags);
}
static unsigned verify(void) { return verify_flags(0); }
int main(void) {
    root_sidecar = "x64 1.2.3.4 a.dll\nx64 1.2.3.4 b.dll\n";
    left_sidecar = "x64 1.2.3.4 shared.dll\n";
    right_sidecar = "x64 1.2.3.4 shared.dll\n";
    assert(!verify() && opened_sidecars == 3 && !failures && resolutions == 3);
    split_folders = 1;
    assert(verify() == 14001 && !failures && !resolutions);
    assert(verify_flags(0x100u) == 126 && failures == 1);
    right_sidecar = "x86 1.2.3.4 shared.dll\n";
    assert(!verify() && !failures);
    split_folders = 0;
    root_sidecar = "x64 1.2.3.4 a.dll\nx64 1.2.3.4 a.dll\n";
    assert(!verify() && opened_sidecars == 2 && !failures && resolutions == 2);
    root_sidecar = "x64 1.2.3.4 a.dll\n";
    left_sidecar = "x64 1.2.3.4 start.exe\n";
    assert(verify() == 1059 && !failures);
    left_sidecar = "?x64 1.2.3.4 missing.dll\n";
    assert(!verify() && !failures);
    left_sidecar = "x64 1.2.3.4 missing.dll\n";
    assert(verify() == 126 && failures == 1 && !resolutions);
    left_sidecar = "x64 1.2.3.5 shared.dll\n";
    assert(verify() == 1150 && failures == 1 && !resolutions);
    puts("Dependency graph traversal passed for shared nodes, architecture-specific conflicts, cycles and required components");
    return 0;
}
'''

with TemporaryDirectory() as work:
    code = Path(work) / "graph.c"
    binary = code.with_suffix(".exe")
    code.write_text(fixture + limits + parse + graph + checks, encoding="utf-8")
    subprocess.run(["clang", "-std=c17", "-Wall", "-Wextra", "-Werror", str(code), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)
