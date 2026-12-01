#include "pa19-patch1412.h"

#include <stddef.h>
#include <mspack.h>
#include <lzx.h>

void *alloc8(size_t bytes);
void free8(void *allocation);
void *memcpy(void *target, const void *source, size_t bytes);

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

typedef struct {
    const uint8_t *bytes;
    unsigned size, offset;
} pa19_input1412;

typedef struct {
    uint8_t *bytes;
    unsigned capacity, offset;
} pa19_output1412;

static int read_delta1412(struct mspack_file *file, void *target, int bytes) {
    pa19_input1412 *input = (void *)file;
    if (bytes < 0) return -1;
    unsigned count = (unsigned)bytes;
    if (count > input->size - input->offset) count = input->size - input->offset;
    if (count) memcpy(target, input->bytes + input->offset, count);
    input->offset += count;
    return (int)count;
}

static int write_delta1412(struct mspack_file *file, void *source, int bytes) {
    pa19_output1412 *output = (void *)file;
    if (bytes < 0 || (unsigned)bytes > output->capacity - output->offset) return -1;
    if (bytes) memcpy(output->bytes + output->offset, source, (unsigned)bytes);
    output->offset += (unsigned)bytes;
    return bytes;
}

static void *allocate_delta1412(struct mspack_system *system, size_t bytes) {
    (void)system;
    return alloc8(bytes);
}

static void copy_delta1412(void *source, void *target, size_t bytes) {
    memcpy(target, source, bytes);
}

static unsigned pa19_frames1412(const uint8_t *data, unsigned bytes, unsigned target_bytes) {
    unsigned frames = (target_bytes + 32767u) / 32768u;
    unsigned at = 0;
    for (unsigned frame = 0; frame < frames; ++frame) {
        if (bytes - at < 2) return 13;
        unsigned packed = data[at] | ((unsigned)data[at + 1] << 8);
        at += 2;
        if (!packed || packed > bytes - at) return 13;
        at += packed;
    }
    return at == bytes ? 0 : 13;
}

unsigned pa19_decode1412(const uint8_t *delta, unsigned delta_bytes, const uint8_t *base,
                         unsigned base_bytes, uint8_t *target, unsigned target_bytes) {
    pa19_patch1412 patch;
    unsigned status = pa19_read1412(delta, delta_bytes, &patch);
    if (status) return status;
    if ((!base && base_bytes) || (!target && target_bytes) || patch.base_bytes != base_bytes ||
        patch.target_bytes != target_bytes || pa19_crc1412(base, base_bytes) != patch.base_crc) return 13;
    if (!patch.stream_bytes) {
        if (base_bytes) memcpy(target, base, base_bytes);
    } else {
        const uint8_t *stream = delta + patch.stream_offset;
        status = pa19_frames1412(stream, patch.stream_bytes, target_bytes);
        if (status) return status;
        unsigned bits = 17, max_bits = patch.large_window ? 25 : 23;
        uint64_t required = ((base_bytes + 32767u) & ~UINT64_C(32767)) + target_bytes;
        while (bits < max_bits && (UINT64_C(1) << bits) < required) ++bits;
        if ((UINT64_C(1) << bits) < base_bytes) return 50;
        pa19_input1412 input = {stream, patch.stream_bytes, 0}, reference = {base, base_bytes, 0};
        pa19_output1412 output = {target, target_bytes, 0};
        struct mspack_system system = {
            .read = read_delta1412, .write = write_delta1412,
            .alloc = allocate_delta1412, .free = free8, .copy = copy_delta1412,
        };
        struct lzxd_stream *decoder = lzxd_init(&system, (void *)&input, (void *)&output,
                                               (int)bits, 0, 4096, target_bytes, 1);
        if (!decoder) return 8;
        int result = lzxd_set_reference_data(decoder, &system, (void *)&reference, base_bytes);
        if (!result) result = lzxd_decompress(decoder, target_bytes);
        lzxd_free(decoder);
        if (result || output.offset != target_bytes) return 13;
    }
    return pa19_crc1412(target, target_bytes) == patch.target_crc ? 0 : 13;
}
