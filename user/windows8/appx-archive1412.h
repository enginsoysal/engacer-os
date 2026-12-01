#ifndef ENGINE_APPX_ARCHIVE1412_H
#define ENGINE_APPX_ARCHIVE1412_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    const uint8_t *data;
    size_t start, cursor, end;
    unsigned remaining;
} appx_archive1412;

typedef struct {
    const uint8_t *compressed;
    size_t compressed_bytes, bytes;
    uint32_t crc;
    unsigned method;
    char name[208];
} appx_member1412;

int appx_open1412(appx_archive1412 *archive, const void *data, size_t bytes);
int appx_next1412(appx_archive1412 *archive, appx_member1412 *member);
int appx_extract1412(const appx_member1412 *member, void *output, size_t capacity);

/* Verify one named unpacked payload against the package's block map. */
int appx_verify_member1412(const void *xml, size_t xml_bytes, const char *name,
                           const void *payload, size_t payload_bytes);

typedef struct {
    char name[51], publisher[256];
    uint16_t version[4];
} appx_identity1412;

/* Read the identity of an x64 AppX or MSIX application package. */
int appx_read_identity1412(const void *xml, size_t bytes, appx_identity1412 *identity);

#endif
