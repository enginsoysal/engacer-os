#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <windows.h>
#include <engine/sha256.h>

static uint64_t cpu_ticks(void)
{
    FILETIME creation, exit, kernel, user;
    if (!GetProcessTimes(GetCurrentProcess(), &creation, &exit, &kernel, &user)) abort();
    return ((uint64_t)kernel.dwHighDateTime << 32) + kernel.dwLowDateTime
         + ((uint64_t)user.dwHighDateTime << 32) + user.dwLowDateTime;
}

int main(int argc, char **argv)
{
    if (argc != 2) return 1;
    FILE *source = fopen(argv[1], "rb");
    if (!source || fseek(source, 0, SEEK_END)) return 2;
    long size = ftell(source);
    if (size <= 0 || fseek(source, 0, SEEK_SET)) return 3;
    unsigned char *data = malloc((size_t)size);
    if (!data || fread(data, 1, (size_t)size, source) != (size_t)size) return 4;
    fclose(source);
    unsigned char digest[32];
    const unsigned repeats = 256;
    uint64_t start = cpu_ticks();
    for (unsigned attempt = 0; attempt < repeats; ++attempt)
        engine_sha256(data, (size_t)size, digest);
    uint64_t elapsed = cpu_ticks() - start;
    printf("%ld %u %llu %u\n", size, repeats, (unsigned long long)elapsed, 10000000u);
    for (unsigned i = 0; i < sizeof(digest); ++i) printf("%02x", digest[i]);
    puts("");
    free(data);
    return elapsed <= 0;
}
