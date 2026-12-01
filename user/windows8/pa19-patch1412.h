#ifndef ENGINE_PA19_PATCH1412_H
#define ENGINE_PA19_PATCH1412_H
#include <stdint.h>

typedef struct {
    uint32_t base_bytes, target_bytes, base_crc, target_crc;
    uint32_t stream_offset, stream_bytes;
    unsigned large_window;
} pa19_patch1412;

/* Read a complete single-base PA19 delta for byte-exact reconstruction. */
unsigned pa19_read1412(const uint8_t *, unsigned, pa19_patch1412 *);
unsigned pa19_decode1412(const uint8_t*,unsigned,const uint8_t*,unsigned,uint8_t*,unsigned);
#endif
