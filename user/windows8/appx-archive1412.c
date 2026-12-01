#include "appx-archive1412.h"
#include "miniz_tinfl.h"
#include <engine/sha256.h>

static unsigned u16(const uint8_t *p) {
    return p[0] | (unsigned)p[1] << 8;
}

static uint32_t u32(const uint8_t *p) {
    return u16(p) | (uint32_t)u16(p + 2) << 16;
}

static uint64_t u64(const uint8_t *p) {
    return u32(p) | (uint64_t)u32(p + 4) << 32;
}

int appx_open1412(appx_archive1412 *archive, const void *data, size_t bytes) {
    if (!archive || !data || bytes < 22) return 0;
    const uint8_t *raw = data;
    size_t end = bytes - 22;
    const uint8_t *record = raw + end;
    unsigned disks = u32(record + 4);
    if (u32(record) != 0x06054b50 || u16(record + 20) ||
        u16(record + 8) != u16(record + 10)) return 0;
    uint64_t count = u16(record + 10), length = u32(record + 12), start = u32(record + 16);
    if (end >= 20 && u32(raw + end - 20) == 0x07064b50) {
        if (disks && disks != UINT32_MAX) return 0;
        const uint8_t *locator = raw + end - 20;
        uint64_t offset = u64(locator + 8);
        if (u32(locator + 4) || u32(locator + 16) != 1 || offset > end - 20 ||
            end - 20 - offset < 56) return 0;
        record = raw + (size_t)offset;
        if (u32(record) != 0x06064b50 || u64(record + 4) != end - 32 - offset ||
            u32(record + 16) || u32(record + 20) || u64(record + 24) != u64(record + 32)) return 0;
        count = u64(record + 32);
        length = u64(record + 40);
        start = u64(record + 48);
        end = (size_t)offset;
    } else if (disks) {
        return 0;
    }
    if (!count || count > 65535 || start > end || length != end - start || count > length / 46)
        return 0;
    *archive = (appx_archive1412){raw, (size_t)start, (size_t)start, end, (unsigned)count};
    return 1;
}

static int path(const uint8_t *raw, unsigned bytes, char *out) {
    unsigned segment = 0;
    for (unsigned i = 0; i < bytes; ++i) {
        unsigned c = raw[i];
        if (c == '/') {
            if (!segment || out[i - 1] == '.' || out[i - 1] == ' ') return 0;
            segment = 0;
        } else {
            if (c < 32 || c >= 127 || c == ':' || c == '\\' || c == '<' || c == '>' ||
                c == '"' || c == '|' || c == '?' || c == '*') return 0;
            ++segment;
        }
        out[i] = (char)c;
    }
    out[bytes] = 0;
    return segment && out[bytes - 1] != '.' && out[bytes - 1] != ' ';
}

static int expand_zip64(const uint8_t *extra, unsigned bytes, uint64_t values[3]) {
    while (bytes >= 4) {
        unsigned size = u16(extra + 2);
        if (size > bytes - 4) return 0;
        if (u16(extra) == 1) {
            const uint8_t *field = extra + 4;
            for (unsigned i = 0; i < 3; ++i) {
                if (values[i] != UINT32_MAX) continue;
                if (size < 8) return 0;
                values[i] = u64(field);
                field += 8;
                size -= 8;
            }
            return 1;
        }
        extra += 4 + size;
        bytes -= 4 + size;
    }
    return 0;
}

int appx_next1412(appx_archive1412 *archive, appx_member1412 *member) {
    if (!archive || !member || !archive->remaining || archive->end - archive->cursor < 46)
        return 0;
    const uint8_t *h = archive->data + archive->cursor;
    unsigned flags = u16(h + 8), method = u16(h + 10);
    unsigned name = u16(h + 28), extra = u16(h + 30);
    size_t record = 46u + name + extra + u16(h + 32);
    if (u32(h) != 0x02014b50 || (flags & ~0x080eu) || (method != 0 && method != 8) ||
        u16(h + 34) || !name || name >= sizeof(member->name) ||
        record > archive->end - archive->cursor || !path(h + 46, name, member->name)) return 0;
    uint64_t values[] = {u32(h + 24), u32(h + 20), u32(h + 42)};
    if ((values[0] == UINT32_MAX || values[1] == UINT32_MAX || values[2] == UINT32_MAX) &&
        !expand_zip64(h + 46 + name, extra, values)) return 0;
    uint64_t bytes = values[0], compressed = values[1], offset = values[2];
    if (bytes > SIZE_MAX || (!method && compressed != bytes) ||
        offset > archive->start || archive->start - offset < 30u + name) return 0;
    const uint8_t *local = archive->data + (size_t)offset;
    uint64_t start = offset + 30 + name + u16(local + 28);
    if (u32(local) != 0x04034b50 || u16(local + 6) != flags || u16(local + 8) != method ||
        u16(local + 26) != name || memcmp(local + 30, h + 46, name) ||
        start > archive->start || compressed > archive->start - start ||
        (archive->remaining == 1 && record != archive->end - archive->cursor)) return 0;
    member->compressed = archive->data + (size_t)start;
    member->compressed_bytes = (size_t)compressed;
    member->bytes = (size_t)bytes;
    member->crc = u32(h + 16);
    member->method = method;
    archive->cursor += record;
    --archive->remaining;
    return 1;
}

int appx_extract1412(const appx_member1412 *member, void *output, size_t capacity) {
    if (!member || !output || member->bytes > capacity) return 0;
    if (member->method == 0) {
        memcpy(output, member->compressed, member->bytes);
    } else {
        tinfl_decompressor decoder;
        tinfl_init(&decoder);
        size_t in = member->compressed_bytes, out = member->bytes;
        tinfl_status result = tinfl_decompress(&decoder, member->compressed, &in, output, output,
                                              &out, TINFL_FLAG_USING_NON_WRAPPING_OUTPUT_BUF);
        if (result != TINFL_STATUS_DONE || in != member->compressed_bytes || out != member->bytes)
            return 0;
    }
    const uint8_t *data = output;
    uint32_t crc = UINT32_MAX;
    for (size_t i = 0; i < member->bytes; ++i) {
        crc ^= data[i];
        for (unsigned bit = 0; bit < 8; ++bit) crc = (crc >> 1) ^ (0xedb88320u & -(crc & 1));
    }
    return ~crc == member->crc;
}

static void block_hash1412(const uint8_t *input, size_t bytes, char hash[44]) {
    static const char alphabet[] =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    uint8_t digest[32];
    engine_sha256(input, bytes, digest);
    size_t i = 0, out = 0;
    for (; i + 2 < sizeof(digest); i += 3) {
        uint32_t bits = (uint32_t)digest[i] << 16 | (unsigned)digest[i + 1] << 8 | digest[i + 2];
        hash[out++] = alphabet[(bits >> 18) & 63];
        hash[out++] = alphabet[(bits >> 12) & 63];
        hash[out++] = alphabet[(bits >> 6) & 63];
        hash[out++] = alphabet[bits & 63];
    }
    hash[out++] = alphabet[digest[i] >> 2];
    hash[out++] = alphabet[((digest[i] & 3) << 4) | (digest[i + 1] >> 4)];
    hash[out++] = alphabet[(digest[i + 1] & 15) << 2];
    hash[out] = '=';
}

int appx_verify_blocks1412(const void *data, size_t bytes, const char *hashes, size_t count) {
    const size_t block_limit = 65536;
    size_t expected = bytes / block_limit + (bytes % block_limit != 0);
    if (expected != count || count > SIZE_MAX / 44 || (count && (!data || !hashes))) return 0;
    const uint8_t *input = data;
    for (size_t block = 0; block < count; ++block) {
        size_t length = bytes < block_limit ? bytes : block_limit;
        char hash[44];
        block_hash1412(input, length, hash);
        if (memcmp(hash, hashes + block * sizeof(hash), sizeof(hash))) return 0;
        input += length;
        bytes -= length;
    }
    return 1;
}
