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

/* Validate archive structure, identity, and payload integrity before staging.
 * Scratch buffers must be distinct and large enough for the unpacked block map
 * and largest payload respectively. Publisher authenticity is a separate gate. */
int appx_verify_package1412(const void *data, size_t bytes,
                            void *map, size_t map_capacity, void *payload, size_t payload_capacity,
                            appx_identity1412 *identity);

/* Bind the authenticated APPX digest table to the file records and footprint.
 * The caller is responsible for authenticating the table and verifying AXCD. */
int appx_verify_signed_records1412(const void *data, size_t bytes,
                                   const void *digests, size_t digest_bytes,
                                   void *scratch, size_t capacity);

#endif
