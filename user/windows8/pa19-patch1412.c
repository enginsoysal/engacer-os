#include "pa19-patch1412.h"

#define PA19_FILE_MAX1412 (32u * 1024u * 1024u)
#define PA19_NO_REBASE1412 0x00040000u
#define PA19_TIMESTAMP1412 0x00800000u
#define PA19_LARGE_WINDOW1412 4u

typedef struct {
    const uint8_t *data;
    unsigned bytes, at, failed;
} pa19_cursor1412;

static unsigned read_byte1412(pa19_cursor1412 *cursor) {
    if (cursor->at == cursor->bytes) {
        cursor->failed = 1;
        return 0;
    }
    return cursor->data[cursor->at++];
}

static uint32_t read_word1412(pa19_cursor1412 *cursor) {
    uint32_t value = 0;
    for (unsigned shift = 0; shift < 32; shift += 8)
        value |= (uint32_t)read_byte1412(cursor) << shift;
    return value;
}

static int64_t read_var1412(pa19_cursor1412 *cursor, unsigned signed_value) {
    unsigned byte = read_byte1412(cursor);
    unsigned negative = signed_value && (byte & 64);
    unsigned shift = signed_value ? 6 : 7;
    uint64_t value = byte & ((1u << shift) - 1);
    while (!(byte & 128)) {
        if (cursor->failed || shift >= 56) {
            cursor->failed = 1;
            return 0;
        }
        byte = read_byte1412(cursor);
        value |= (uint64_t)(byte & 127) << shift;
        shift += 7;
    }
    return negative ? -(int64_t)value : (int64_t)value;
}

static uint32_t pa19_crc1412(const uint8_t *data, unsigned bytes) {
    uint32_t crc = UINT32_MAX;
    for (unsigned i = 0; i < bytes; ++i) {
        crc ^= data[i];
        for (unsigned bit = 0; bit < 8; ++bit)
            crc = (crc >> 1) ^ (0xedb88320u & (0u - (crc & 1u)));
    }
    return ~crc;
}

unsigned pa19_read1412(const uint8_t *data, unsigned bytes, pa19_patch1412 *out) {
    if (!data || !out || bytes < 20 || bytes > PA19_FILE_MAX1412) return 13;
    pa19_cursor1412 cursor = {.data = data, .bytes = bytes};
    if (read_word1412(&cursor) != 0x39314150u) return 13;
    uint32_t flags = read_word1412(&cursor);
    if (flags & ~0x00ff0007u) return 50;
    if (flags & PA19_TIMESTAMP1412) (void)read_word1412(&cursor);
    if (!(flags & PA19_NO_REBASE1412)) (void)read_var1412(&cursor, 0);

    pa19_patch1412 patch = {.large_window = !!(flags & PA19_LARGE_WINDOW1412)};
    int64_t target = read_var1412(&cursor, 0);
    patch.target_crc = read_word1412(&cursor);
    unsigned bases = read_byte1412(&cursor);
    if (cursor.failed || target > PA19_FILE_MAX1412 || !bases) return 13;
    if (bases != 1) return 50;

    int64_t base = target + read_var1412(&cursor, 1);
    patch.base_crc = read_word1412(&cursor);
    unsigned ignore = read_byte1412(&cursor);
    unsigned retain = ignore ? 0 : read_byte1412(&cursor);
    int64_t normalized = (ignore || retain) ? 0 : read_var1412(&cursor, 0);
    if (cursor.failed || base < 0 || base > PA19_FILE_MAX1412) return 13;
    if (ignore || retain || normalized) return 50;
    int64_t stream_bytes = read_var1412(&cursor, 0);
    if (cursor.failed || bytes - cursor.at < 4 ||
        stream_bytes != (int64_t)(bytes - cursor.at - 4) ||
        (!stream_bytes && base != target) || pa19_crc1412(data, bytes) != UINT32_MAX) return 13;

    patch.base_bytes = (uint32_t)base;
    patch.target_bytes = (uint32_t)target;
    patch.stream_offset = cursor.at;
    patch.stream_bytes = (uint32_t)stream_bytes;
    *out = patch;
    return 0;
}
