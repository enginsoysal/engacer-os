#include "appx-archive1412.h"
#include "miniz_tinfl.h"
#include "bearssl_rsa.h"
#include <engine/sha256.h>
#include <engine/wintxn147.h>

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


typedef struct { const uint8_t *p, *end; } xml_cursor1412;
typedef struct { const uint8_t *p; size_t length; } xml_value1412;

static int xml_equals1412(xml_value1412 value, const char *text) {
    size_t i = 0;
    while (i < value.length && text[i] && value.p[i] == (uint8_t)text[i]) ++i;
    return i == value.length && !text[i];
}

static void xml_space1412(xml_cursor1412 *xml) {
    while (xml->p < xml->end && (*xml->p == ' ' || *xml->p == '\t' ||
           *xml->p == '\r' || *xml->p == '\n')) ++xml->p;
}

static int xml_take1412(xml_cursor1412 *xml, const char *text) {
    const uint8_t *p = xml->p;
    while (*text) {
        if (p == xml->end || *p++ != (uint8_t)*text++) return 0;
    }
    xml->p = p;
    return 1;
}

static int xml_tag1412(xml_cursor1412 *xml, const char *tag) {
    xml_cursor1412 next = *xml;
    if (!xml_take1412(&next, tag) || next.p == next.end) return 0;
    const uint8_t *start = next.p;
    xml_space1412(&next);
    if (next.p == start && *start != '>' && *start != '/') return 0;
    *xml = next;
    return 1;
}

static int xml_name1412(xml_cursor1412 *xml, xml_value1412 *key) {
    key->p = xml->p;
    while (xml->p < xml->end) {
        unsigned c = *xml->p;
        if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
              (c >= '0' && c <= '9') || c == ':' || c == '_' || c == '-')) break;
        ++xml->p;
    }
    key->length = (size_t)(xml->p - key->p);
    return key->length != 0;
}

static int xml_attribute1412(xml_cursor1412 *xml, xml_value1412 *key,
                            xml_value1412 *value) {
    xml_space1412(xml);
    if (!xml_name1412(xml, key)) return 0;
    xml_space1412(xml);
    if (!xml_take1412(xml, "=")) return 0;
    xml_space1412(xml);
    if (xml->p == xml->end || (*xml->p != '"' && *xml->p != 39)) return 0;
    unsigned quote = *xml->p++;
    value->p = xml->p;
    while (xml->p < xml->end && *xml->p != quote && *xml->p != '<') ++xml->p;
    if (xml->p == xml->end || *xml->p != quote) return 0;
    value->length = (size_t)(xml->p++ - value->p);
    return 1;
}

static int xml_size1412(xml_value1412 value, size_t *size) {
    if (!value.length) return 0;
    *size = 0;
    for (size_t i = 0; i < value.length; ++i) {
        unsigned digit = value.p[i] - '0';
        if (digit > 9 || *size > (SIZE_MAX - digit) / 10) return 0;
        *size = *size * 10 + digit;
    }
    return 1;
}

static int xml_matches_file1412(xml_value1412 value, const char *name) {
    xml_cursor1412 xml = {value.p, value.p + value.length};
    while (xml.p < xml.end) {
        unsigned c = *xml.p++;
        if (c == 92) c = '/';
        if (c == '&') {
            if (xml_take1412(&xml, "amp;")) c = '&';
            else if (xml_take1412(&xml, "apos;")) c = 39;
            else return 0;
        }
        if (c != (uint8_t)*name || !*name) return 0;
        ++name;
    }
    return !*name;
}

static int xml_block1412(xml_cursor1412 *xml, const uint8_t *payload,
                        size_t bytes, int verify) {
    xml_value1412 key, value, hash = {0};
    for (;;) {
        xml_space1412(xml);
        if (xml_take1412(xml, "/>")) break;
        if (!xml_attribute1412(xml, &key, &value)) return 0;
        if (xml_equals1412(key, "Hash")) {
            if (hash.p || value.length != 44) return 0;
            hash = value;
        }
    }
    if (!hash.p) return 0;
    if (!verify) return 1;
    char expected[44];
    block_hash1412(payload, bytes, expected);
    return !memcmp(hash.p, expected, sizeof(expected));
}

static int verify_member1412(const void *data, size_t xml_bytes, const char *name,
                             const void *payload, size_t payload_bytes, unsigned *mapped) {
    if (!data || !xml_bytes || !name || !*name || (!payload && payload_bytes)) return 0;
    xml_cursor1412 xml = {data, (const uint8_t *)data + xml_bytes};
    (void)xml_take1412(&xml, "\xef\xbb\xbf");
    xml_space1412(&xml);
    if (xml_take1412(&xml, "<?xml")) {
        while (xml.p < xml.end && !xml_take1412(&xml, "?>")) ++xml.p;
        xml_space1412(&xml);
    }
    if (!xml_tag1412(&xml, "<BlockMap")) return 0;
    int sha256 = 0, ns = 0, matched = 0;
    unsigned files = 0;
    xml_value1412 key, value;
    for (;;) {
        xml_space1412(&xml);
        if (xml_take1412(&xml, ">")) break;
        if (!xml_attribute1412(&xml, &key, &value)) return 0;
        if (xml_equals1412(key, "HashMethod")) {
            if (sha256 || !xml_equals1412(value, "http://www.w3.org/2001/04/xmlenc#sha256")) return 0;
            sha256 = 1;
        }
        if (xml_equals1412(key, "xmlns")) {
            if (ns || !xml_equals1412(value, "http://schemas.microsoft.com/appx/2010/blockmap")) return 0;
            ns = 1;
        }
    }
    if (!sha256 || !ns) return 0;
    for (;;) {
        xml_space1412(&xml);
        if (xml_take1412(&xml, "</BlockMap>")) break;
        if (files == 256 || !xml_tag1412(&xml, "<File")) return 0;
        ++files;
        size_t remaining = 0;
        int has_name = 0, has_size = 0, verify = 0, empty = 0;
        for (;;) {
            xml_space1412(&xml);
            if (xml_take1412(&xml, ">")) break;
            if ((empty = xml_take1412(&xml, "/>"))) break;
            if (!xml_attribute1412(&xml, &key, &value)) return 0;
            if (xml_equals1412(key, "Name")) {
                if (has_name || !value.length) return 0;
                has_name = 1;
                verify = xml_matches_file1412(value, name);
            }
            if (xml_equals1412(key, "Size")) {
                if (has_size || !xml_size1412(value, &remaining)) return 0;
                has_size = 1;
            }
        }
        if (!has_name || !has_size || (verify && (matched || remaining != payload_bytes))) return 0;
        if (verify) matched = 1;
        const uint8_t *input = payload;
        int file_hash = 0;
        while (!empty) {
            xml_space1412(&xml);
            if (xml_take1412(&xml, "</File>")) break;
            if (xml_tag1412(&xml, "<b4:FileHash")) {
                if (remaining || file_hash || !xml_block1412(&xml, payload, payload_bytes, verify)) return 0;
                file_hash = 1;
                continue;
            }
            size_t bytes = remaining < 65536 ? remaining : 65536;
            if (!bytes || !xml_tag1412(&xml, "<Block") ||
                !xml_block1412(&xml, input, bytes, verify)) return 0;
            if (verify) input += bytes;
            remaining -= bytes;
        }
        if (remaining) return 0;
    }
    xml_space1412(&xml);
    if (mapped) *mapped = files;
    return matched && xml.p == xml.end;
}

int appx_verify_member1412(const void *data, size_t xml_bytes, const char *name,
                           const void *payload, size_t payload_bytes) {
    return verify_member1412(data, xml_bytes, name, payload, payload_bytes, NULL);
}

static int identity_version1412(xml_value1412 value, uint16_t version[4]) {
    const uint8_t *start = value.p, *end = value.p + value.length;
    for (unsigned i = 0; i < 4; ++i) {
        const uint8_t *next = start;
        while (next < end && *next != '.') ++next;
        size_t number;
        if (!xml_size1412((xml_value1412){start, (size_t)(next - start)}, &number) ||
            number > UINT16_MAX || (i == 3) != (next == end)) return 0;
        version[i] = (uint16_t)number;
        start = next < end ? next + 1 : end;
    }
    return version[0] != 0;
}

static int identity_name1412(xml_value1412 value, char name[51]) {
    if (value.length < 3 || value.length > 50) return 0;
    for (size_t i = 0; i < value.length; ++i) {
        unsigned c = value.p[i];
        if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
              (c >= '0' && c <= '9') || c == '.' || c == '-')) return 0;
        name[i] = (char)c;
    }
    name[value.length] = 0;
    return 1;
}

static int identity_publisher1412(xml_value1412 value, char publisher[256]) {
    xml_cursor1412 xml = {value.p, value.p + value.length};
    size_t bytes = 0;
    while (xml.p < xml.end) {
        unsigned c = *xml.p++;
        if (c == '&') {
            if (xml_take1412(&xml, "amp;")) c = '&';
            else if (xml_take1412(&xml, "apos;")) c = 39;
            else if (xml_take1412(&xml, "quot;")) c = '"';
            else if (xml_take1412(&xml, "lt;")) c = '<';
            else if (xml_take1412(&xml, "gt;")) c = '>';
            else return 0;
        }
        if (c < 32 || c >= 127 || bytes == 255) return 0;
        publisher[bytes++] = (char)c;
    }
    publisher[bytes] = 0;
    return bytes != 0;
}

static int manifest_namespace1412(xml_value1412 value) {
    return xml_equals1412(value, "http://schemas.microsoft.com/appx/manifest/foundation/windows10") ||
           xml_equals1412(value, "http://schemas.microsoft.com/appx/2010/manifest") ||
           xml_equals1412(value, "http://schemas.microsoft.com/appx/2013/manifest");
}

static int archive_name_equal1412(const uint8_t *, const uint8_t *, unsigned);

static int read_manifest1412(const void *data, size_t bytes, appx_identity1412 *identity,
                             char executable[208], appx_dependencies1412 *dependencies) {
    if (!data || !bytes || !identity) return 0;
    xml_cursor1412 xml = {data, (const uint8_t *)data + bytes};
    (void)xml_take1412(&xml, "\xef\xbb\xbf");
    xml_space1412(&xml);
    if (xml_take1412(&xml, "<?xml")) {
        while (xml.p < xml.end && !xml_take1412(&xml, "?>")) ++xml.p;
        xml_space1412(&xml);
    }
    if (dependencies) dependencies->count = dependencies->framework = 0;
    appx_identity1412 parsed = {0};
    xml_value1412 stack[32], tag, key, value;
    unsigned depth = 0, ns = 0, fields = 0, identities = 0, apps = 0, frameworks = 0;
    unsigned framework_activation = 0;
    do {
        if (!depth) {
            xml_space1412(&xml);
            if (xml.p == xml.end || *xml.p != '<') return 0;
        }
        while (xml.p < xml.end && *xml.p != '<') ++xml.p;
        if (xml_take1412(&xml, "<!--")) {
            while (xml.p < xml.end && !xml_take1412(&xml, "-->")) ++xml.p;
            if (xml.p == xml.end) return 0;
            continue;
        }
        if (xml_take1412(&xml, "</")) {
            if (!depth || !xml_name1412(&xml, &tag)) return 0;
            xml_value1412 open = stack[--depth];
            xml_space1412(&xml);
            if (tag.length != open.length || memcmp(tag.p, open.p, tag.length) ||
                !xml_take1412(&xml, ">")) return 0;
            if (!depth) break;
            continue;
        }
        if (depth == sizeof(stack) / sizeof(*stack) || !xml_take1412(&xml, "<") ||
            !xml_name1412(&xml, &tag) || (!depth && !xml_equals1412(tag, "Package"))) return 0;
        if (executable && ((depth == 2 && xml_equals1412(stack[1], "Dependencies") &&
                            !xml_equals1412(tag, "TargetDeviceFamily") &&
                            !(dependencies && xml_equals1412(tag, "PackageDependency"))) ||
                           xml_equals1412(tag, "Extensions"))) return 0;
        if (dependencies && ((depth == 1 && xml_equals1412(tag, "Applications")) ||
                             xml_equals1412(tag, "Extensions"))) framework_activation = 1;
        int reads_identity = depth == 1 && xml_equals1412(tag, "Identity");
        if (reads_identity && identities++) return 0;
        int reads_properties = dependencies && depth == 1 && xml_equals1412(tag, "Properties");
        int reads_framework = dependencies && depth == 2 && xml_equals1412(stack[1], "Properties") &&
                              xml_equals1412(tag, "Framework");
        if (reads_framework && frameworks++) return 0;
        int reads_dependencies = dependencies && depth == 1 && xml_equals1412(tag, "Dependencies");
        int reads_dependency = dependencies && depth == 2 && xml_equals1412(stack[0], "Package") &&
                               xml_equals1412(stack[1], "Dependencies") &&
                               xml_equals1412(tag, "PackageDependency");
        appx_identity1412 dependency = {0};
        unsigned dependency_fields = 0;
        int reads_app = executable && depth == 2 && xml_equals1412(stack[1], "Applications") &&
                        xml_equals1412(tag, "Application");
        if (reads_app && apps++) return 0;
        unsigned launch_fields = 0;
        for (;;) {
            xml_space1412(&xml);
            if (xml_take1412(&xml, "/>")) {
                if (reads_framework) return 0;
                break;
            }
            if (xml_take1412(&xml, ">")) {
                if (reads_dependency) return 0;
                if (reads_framework) {
                    xml_space1412(&xml);
                    if (xml_take1412(&xml, "true") || xml_take1412(&xml, "1")) dependencies->framework = 1;
                    else if (!xml_take1412(&xml, "false") && !xml_take1412(&xml, "0")) return 0;
                    xml_space1412(&xml);
                    if (!xml_take1412(&xml, "</Framework>")) return 0;
                    break;
                }
                stack[depth++] = tag;
                break;
            }
            if (!xml_attribute1412(&xml, &key, &value)) return 0;
            if (reads_framework) return 0;
            if (reads_dependency) {
                unsigned field;
                int valid;
                if (xml_equals1412(key, "Name")) {
                    field = 1; valid = identity_name1412(value, dependency.name);
                } else if (xml_equals1412(key, "Publisher")) {
                    field = 2; valid = identity_publisher1412(value, dependency.publisher);
                } else if (xml_equals1412(key, "MinVersion")) {
                    field = 4; valid = identity_version1412(value, dependency.version);
                } else if (xml_equals1412(key, "MaxMajorVersionTested") ||
                           xml_equals1412(key, "uap6:Optional")) {
                    continue;
                } else return 0;
                if (!valid || (dependency_fields & field)) return 0;
                dependency_fields |= field;
                continue;
            }
            if (xml_equals1412(key, "xmlns")) {
                if (reads_dependencies || reads_properties) return 0;
                if (reads_identity || reads_app || (executable && depth == 1 &&
                    xml_equals1412(tag, "Applications")) || (!depth && (ns++ || !manifest_namespace1412(value)))) return 0;
            }
            if (reads_app) {
                if (xml_equals1412(key, "Executable")) {
                    if ((launch_fields & 1) || !value.length || value.length >= 208) return 0;
                    uint8_t normalized[208];
                    for (size_t i = 0; i < value.length; ++i)
                        normalized[i] = value.p[i] == 92 ? '/' : value.p[i];
                    if (!path(normalized, (unsigned)value.length, executable)) return 0;
                    launch_fields |= 1;
                } else if (xml_equals1412(key, "EntryPoint")) {
                    if ((launch_fields & 2) ||
                        !xml_equals1412(value, "Windows.FullTrustApplication")) return 0;
                    launch_fields |= 2;
                }
            }
            if (!reads_identity) continue;
            unsigned field = 0;
            int valid = 1;
            if (xml_equals1412(key, "Name")) { field = 1; valid = identity_name1412(value, parsed.name); }
            if (xml_equals1412(key, "Publisher")) { field = 2; valid = identity_publisher1412(value, parsed.publisher); }
            if (xml_equals1412(key, "Version")) { field = 4; valid = identity_version1412(value, parsed.version); }
            if (xml_equals1412(key, "ProcessorArchitecture")) { field = 8; valid = xml_equals1412(value, "x64"); }
            if (xml_equals1412(key, "ResourceId")) { field = 16; valid = !value.length; }
            if (!valid || (fields & field)) return 0;
            fields |= field;
        }
        if (reads_app && launch_fields != 3) return 0;
        if (reads_dependency) {
            if (dependency_fields != 7 || dependencies->count == APPX_DEPENDENCY_LIMIT1412) return 0;
            unsigned name_bytes = (unsigned)strlen(dependency.name);
            for (unsigned i = 0; i < dependencies->count; ++i) {
                const char *prior = dependencies->packages[i].name;
                if (strlen(prior) == name_bytes &&
                    archive_name_equal1412((const uint8_t *)prior, (const uint8_t *)dependency.name,
                                           name_bytes)) return 0;
            }
            dependencies->packages[dependencies->count++] = dependency;
        }
    } while (xml.p < xml.end);
    xml_space1412(&xml);
    if (depth || !ns || (executable && apps != 1) || identities != 1 || (fields & 15) != 15 || xml.p != xml.end) return 0;
    if (dependencies && dependencies->framework && framework_activation) return 0;
    *identity = parsed;
    return 1;
}

int appx_read_identity1412(const void *data, size_t bytes, appx_identity1412 *identity) {
    return read_manifest1412(data, bytes, identity, NULL, NULL);
}

int appx_read_framework1412(const void *data, size_t bytes, appx_identity1412 *identity,
                            appx_dependencies1412 *dependencies) {
    return dependencies && read_manifest1412(data, bytes, identity, NULL, dependencies) &&
           dependencies->framework;
}

int appx_identity_code1412(const appx_identity1412 *identity, char code[39]) {
    static const char hex[] = "0123456789ABCDEF";
    const char domain[] = "Engacer OS AppX application identity";
    uint8_t digest[32];
    engine_sha256_context hash;
    engine_sha256_init(&hash);
    if (!engine_sha256_update(&hash, domain, sizeof(domain)) ||
        !engine_sha256_update(&hash, identity->name, strlen(identity->name) + 1) ||
        !engine_sha256_update(&hash, identity->publisher, strlen(identity->publisher) + 1) ||
        !engine_sha256_final(&hash, digest)) return 0;
    digest[6] = (uint8_t)((digest[6] & 15) | 0x80);
    digest[8] = (uint8_t)((digest[8] & 63) | 0x80);
    unsigned out = 0;
    code[out++] = '{';
    for (unsigned i = 0; i < 16; ++i) {
        if (i == 4 || i == 6 || i == 8 || i == 10) code[out++] = '-';
        code[out++] = hex[digest[i] >> 4];
        code[out++] = hex[digest[i] & 15];
    }
    code[out++] = '}';
    code[out] = 0;
    return 1;
}

int appx_read_desktop1412(const void *data, size_t bytes, appx_desktop1412 *desktop) {
    appx_desktop1412 parsed = {0};
    if (!desktop || !read_manifest1412(data, bytes, &parsed.identity, parsed.executable, NULL) ||
        !appx_identity_code1412(&parsed.identity, parsed.code)) return 0;
    *desktop = parsed;
    return 1;
}

static unsigned fold_path1412(unsigned c) {
    return c >= 'A' && c <= 'Z' ? c + ('a' - 'A') : c;
}

static int archive_name_equal1412(const uint8_t *a, const uint8_t *b, unsigned bytes) {
    for (unsigned i = 0; i < bytes; ++i)
        if (fold_path1412(a[i]) != fold_path1412(b[i])) return 0;
    return 1;
}

int appx_framework_matches1412(const appx_identity1412 *requirement,
                               const appx_identity1412 *candidate,
                               const appx_dependencies1412 *candidate_manifest) {
    if (!requirement || !candidate || !candidate_manifest || !candidate_manifest->framework) return 0;
    unsigned name_bytes = (unsigned)strlen(requirement->name);
    unsigned publisher_bytes = (unsigned)strlen(requirement->publisher);
    if (!name_bytes || !publisher_bytes || strlen(candidate->name) != name_bytes ||
        strlen(candidate->publisher) != publisher_bytes ||
        !archive_name_equal1412((const uint8_t *)requirement->name, (const uint8_t *)candidate->name,
                               name_bytes) || memcmp(requirement->publisher, candidate->publisher,
                                                    publisher_bytes)) return 0;
    for (unsigned i = 0; i < 4; ++i)
        if (candidate->version[i] != requirement->version[i])
            return candidate->version[i] > requirement->version[i];
    return 1;
}

static int member_named1412(const appx_member1412 *member, const char *name) {
    const char *candidate = member->name;
    while (*candidate && *candidate == *name) { ++candidate; ++name; }
    return !*candidate && !*name;
}

static int appx_footprint1412(const appx_member1412 *member) {
    return member_named1412(member, "AppxBlockMap.xml") ||
           member_named1412(member, "[Content_Types].xml") ||
           member_named1412(member, "AppxSignature.p7x") ||
           member_named1412(member, "AppxMetadata/CodeIntegrity.cat");
}

int appx_member_payload1412(const appx_member1412 *member) {
    return member && !appx_footprint1412(member);
}

int appx_verify_dependencies1412(const void *data, size_t bytes,
                                 void *map, size_t map_capacity, void *payload, size_t payload_capacity,
                                 appx_identity1412 *identity, appx_dependencies1412 *dependencies) {
    appx_archive1412 archive;
    if (!map || !payload || !identity || !appx_open1412(&archive, data, bytes) ||
        archive.remaining > 256) return 0;
    appx_archive1412 walk = archive;
    const uint8_t *records[256];
    unsigned count = 0, has_types = 0;
    size_t map_bytes = 0;
    while (walk.remaining) {
        const uint8_t *header = walk.data + walk.cursor;
        appx_member1412 member;
        if (!appx_next1412(&walk, &member)) return 0;
        unsigned length = u16(header + 28);
        for (unsigned i = 0; i < count; ++i) {
            if (u16(records[i] + 28) == length &&
                archive_name_equal1412(records[i] + 46, header + 46, length)) return 0;
        }
        records[count++] = header;
        if (member_named1412(&member, "AppxBlockMap.xml")) {
            if (!member.bytes || member.bytes > 1024 * 1024 ||
                !appx_extract1412(&member, map, map_capacity)) return 0;
            map_bytes = member.bytes;
        }
        if (member_named1412(&member, "[Content_Types].xml")) has_types = 1;
    }
    if (!map_bytes || !has_types) return 0;
    unsigned has_manifest = 0, verified = 0, mapped = 0;
    appx_identity1412 parsed;
    while (archive.remaining) {
        appx_member1412 member;
        if (!appx_next1412(&archive, &member)) return 0;
        if (appx_footprint1412(&member)) continue;
        if (!appx_extract1412(&member, payload, payload_capacity) ||
            !verify_member1412(map, map_bytes, member.name, payload, member.bytes, &mapped)) return 0;
        ++verified;
        if (member_named1412(&member, "AppxManifest.xml")) {
            if (!read_manifest1412(payload, member.bytes, &parsed, NULL, dependencies)) return 0;
            has_manifest = 1;
        }
    }
    if (!has_manifest || verified != mapped) return 0;
    *identity = parsed;
    return 1;
}

int appx_verify_package1412(const void *data, size_t bytes,
                            void *map, size_t map_capacity, void *payload, size_t payload_capacity,
                            appx_identity1412 *identity) {
    return appx_verify_dependencies1412(data, bytes, map, map_capacity, payload,
                                      payload_capacity, identity, NULL);
}

static int appx_pe64_executable1412(const uint8_t *data, size_t bytes) {
    if (bytes < 64 || u16(data) != 0x5a4d) return 0;
    uint32_t offset = u32(data + 60);
    if (offset > bytes - 24) return 0;
    const uint8_t *header = data + offset;
    unsigned flags = u16(header + 22), optional = u16(header + 20);
    const uint8_t *pe = header + 24;
    return u32(header) == 0x00004550 && u16(header + 4) == 0x8664 &&
           u16(header + 6) != 0 && (flags & 2) && !(flags & 0x2000) &&
           optional >= 70 && optional <= bytes - offset - 24 &&
           u16(pe) == 0x20b && (u16(pe + 68) == 2 || u16(pe + 68) == 3);
}

static int appx_path_conflict1412(const uint8_t *a, unsigned an,
                                 const uint8_t *b, unsigned bn) {
    unsigned short_length = an < bn ? an : bn;
    if (!archive_name_equal1412(a, b, short_length)) return 0;
    return an == bn || (an < bn ? b[an] : a[bn]) == '/';
}

static int appx_plan1412(const void *data, size_t bytes,
                         void *map, size_t map_capacity, void *payload, size_t payload_capacity,
                         appx_install_plan1412 *plan, unsigned framework, unsigned chain) {
    appx_identity1412 identity;
    appx_dependencies1412 dependencies;
    appx_archive1412 archive;
    if (!plan || !appx_verify_dependencies1412(data, bytes, map, map_capacity, payload,
                                               payload_capacity, &identity, &dependencies) ||
        dependencies.framework != framework || (!framework && !chain && dependencies.count) ||
        !appx_open1412(&archive, data, bytes)) return 0;
    appx_install_plan1412 parsed = {0};
    const uint8_t *records[256];
    while (archive.remaining) {
        const uint8_t *header = archive.data + archive.cursor;
        appx_member1412 member;
        if (!appx_next1412(&archive, &member)) return 0;
        if (appx_footprint1412(&member)) continue;
        unsigned length = u16(header + 28);
        unsigned path_limit = 255 - WIN_PRODUCT_ROOT_BYTES147 - sizeof("/.EngacerMSI/maintenance/Package/") + 1;
        if (framework) path_limit -= sizeof(WIN_COMPONENT_DIR1412) - 1 + 38;
        if (length > path_limit || !win_tx_relative147(member.name, '/') ||
            member.bytes > UINT64_MAX - parsed.payload_bytes) return 0;
        for (unsigned i = 0; i < parsed.files; ++i)
            if (appx_path_conflict1412(records[i] + 46, u16(records[i] + 28),
                                      header + 46, length)) return 0;
        records[parsed.files++] = header;
        parsed.payload_bytes += member.bytes;
        if (!framework && member_named1412(&member, "AppxManifest.xml")) {
            if (!appx_extract1412(&member, payload, payload_capacity)) return 0;
            if (chain) {
                if (!read_manifest1412(payload, member.bytes, &parsed.desktop.identity,
                                       parsed.desktop.executable, &dependencies) ||
                    !appx_identity_code1412(&parsed.desktop.identity, parsed.desktop.code)) return 0;
            } else if (!appx_read_desktop1412(payload, member.bytes, &parsed.desktop)) return 0;
        }
    }
    if (framework) {
        parsed.desktop.identity = identity;
        if (!appx_identity_code1412(&identity, parsed.desktop.code)) return 0;
        *plan = parsed;
        return 1;
    }
    appx_archive1412 find;
    if (!appx_open1412(&find, data, bytes)) return 0;
    while (find.remaining) {
        appx_member1412 member;
        if (!appx_next1412(&find, &member)) return 0;
        if (!member_named1412(&member, parsed.desktop.executable) || appx_footprint1412(&member))
            continue;
        if (!appx_extract1412(&member, payload, payload_capacity) ||
            !appx_pe64_executable1412(payload, member.bytes)) return 0;
        *plan = parsed;
        return 1;
    }
    return 0;
}

int appx_plan_desktop1412(const void *data, size_t bytes,
                          void *map, size_t map_capacity, void *payload, size_t payload_capacity,
                          appx_install_plan1412 *plan) {
    return appx_plan1412(data, bytes, map, map_capacity, payload, payload_capacity, plan, 0, 0);
}

int appx_plan_framework1412(const void *data, size_t bytes,
                            void *map, size_t map_capacity, void *payload, size_t payload_capacity,
                            appx_install_plan1412 *plan) {
    return appx_plan1412(data, bytes, map, map_capacity, payload, payload_capacity, plan, 1, 0);
}

int appx_plan_desktop_chain1412(const void *data, size_t bytes,
                               void *map, size_t map_capacity, void *payload, size_t payload_capacity,
                               appx_install_plan1412 *plan) {
    return appx_plan1412(data, bytes, map, map_capacity, payload, payload_capacity, plan, 0, 1);
}

static int sha_matches1412(const void *data, size_t bytes, const uint8_t expected[32]) {
    uint8_t actual[32];
    engine_sha256(data, bytes, actual);
    return !memcmp(actual, expected, sizeof(actual));
}

static void put_le1412(uint8_t *out, uint64_t value, unsigned bytes) {
    for (unsigned i = 0; i < bytes; ++i) {
        out[i] = (uint8_t)value;
        value >>= 8;
    }
}

static int hash_directory_end1412(engine_sha256_context *hash, const appx_archive1412 *archive,
                                  size_t bytes, unsigned count, size_t length, size_t offset) {
    uint8_t end[22];
    memcpy(end, archive->data + bytes - sizeof(end), sizeof(end));
    if (archive->end != bytes - sizeof(end)) {
        uint8_t record[56], locator[20];
        const uint8_t *trailer = archive->data + archive->end;
        memcpy(record, trailer, sizeof(record));
        memcpy(locator, archive->data + bytes - sizeof(end) - sizeof(locator), sizeof(locator));
        put_le1412(record + 24, count, 8);
        put_le1412(record + 32, count, 8);
        put_le1412(record + 40, length, 8);
        put_le1412(record + 48, offset, 8);
        put_le1412(locator + 8, offset + length, 8);
        if (!engine_sha256_update(hash, record, sizeof(record)) ||
            !engine_sha256_update(hash, trailer + sizeof(record),
                                  bytes - sizeof(end) - sizeof(locator) - archive->end - sizeof(record)) ||
            !engine_sha256_update(hash, locator, sizeof(locator))) return 0;
    }
    if (u16(end + 8) != UINT16_MAX) put_le1412(end + 8, count, 2);
    if (u16(end + 10) != UINT16_MAX) put_le1412(end + 10, count, 2);
    if (u32(end + 12) != UINT32_MAX) put_le1412(end + 12, length, 4);
    if (u32(end + 16) != UINT32_MAX) put_le1412(end + 16, offset, 4);
    return engine_sha256_update(hash, end, sizeof(end));
}

int appx_verify_signed_records1412(const void *data, size_t bytes,
                                   const void *digests, size_t digest_bytes,
                                   void *scratch, size_t capacity) {
    const uint8_t *table = digests;
    const unsigned row_bytes = 36;
    if (!table || !scratch || (digest_bytes != 148 && digest_bytes != 184) ||
        memcmp(table, "APPX", 4) || memcmp(table + 4, "AXPC", 4) ||
        memcmp(table + 4 + row_bytes, "AXCD", 4) ||
        memcmp(table + 4 + row_bytes * 2, "AXCT", 4) ||
        memcmp(table + 4 + row_bytes * 3, "AXBM", 4) ||
        (digest_bytes == 184 && memcmp(table + 4 + row_bytes * 4, "AXCI", 4))) return 0;
    appx_archive1412 archive;
    if (!appx_open1412(&archive, data, bytes) || archive.remaining > 256) return 0;
    unsigned seen = 0, directory_entries = 0;
    size_t directory_bytes = 0, signature_at = 0, last_payload_byte = 0;
    engine_sha256_context directory_hash;
    engine_sha256_init(&directory_hash);
    const unsigned required = digest_bytes == 184 ? 29 : 13;
    while (archive.remaining) {
        const uint8_t *header = archive.data + archive.cursor;
        appx_member1412 member;
        if (!appx_next1412(&archive, &member)) return 0;
        if (member_named1412(&member, "AppxSignature.p7x")) {
            uint64_t values[] = {u32(header + 24), u32(header + 20), u32(header + 42)};
            if (values[2] == UINT32_MAX &&
                !expand_zip64(header + 46 + u16(header + 28), u16(header + 30), values)) return 0;
            if ((seen & 1) || values[2] > archive.start ||
                !sha_matches1412(data, (size_t)values[2], table + 8)) return 0;
            signature_at = (size_t)values[2];
            seen |= 1;
            continue;
        }
        size_t record_bytes = (size_t)(archive.data + archive.cursor - header);
        if (!engine_sha256_update(&directory_hash, header, record_bytes)) return 0;
        directory_bytes += record_bytes;
        ++directory_entries;
        size_t payload_end = (size_t)(member.compressed - archive.data) + member.compressed_bytes;
        if (payload_end > last_payload_byte) last_payload_byte = payload_end;
        unsigned row = 0;
        if (member_named1412(&member, "[Content_Types].xml")) row = 2;
        else if (member_named1412(&member, "AppxBlockMap.xml")) row = 3;
        else if (member_named1412(&member, "AppxMetadata/CodeIntegrity.cat")) row = 4;
        if (!row) continue;
        if ((seen & (1u << row)) || 8 + row_bytes * row >= digest_bytes ||
            !appx_extract1412(&member, scratch, capacity) ||
            !sha_matches1412(scratch, member.bytes, table + 8 + row_bytes * row)) return 0;
        seen |= 1u << row;
    }
    uint8_t actual[32];
    return seen == required && last_payload_byte <= signature_at &&
           hash_directory_end1412(&directory_hash, &archive, bytes, directory_entries,
                                  directory_bytes, signature_at) &&
           engine_sha256_final(&directory_hash, actual) && !memcmp(actual, table + 44, sizeof(actual));
}

typedef struct { const uint8_t *p; size_t bytes; } der_view1412;

static int der_take1412(der_view1412 *source, unsigned tag, der_view1412 *value) {
    if (source->bytes < 2 || source->p[0] != tag) return 0;
    size_t header = 2, bytes = source->p[1];
    if (bytes & 128) {
        size_t count = bytes & 127;
        if (!count || count > sizeof(size_t) || count > source->bytes - header ||
            !source->p[header]) return 0;
        bytes = 0;
        while (count--) bytes = (bytes << 8) | source->p[header++];
        if (bytes < 128) return 0;
    }
    if (bytes > source->bytes - header) return 0;
    *value = (der_view1412){source->p + header, bytes};
    source->p += header + bytes;
    source->bytes -= header + bytes;
    return 1;
}

static int der_oid1412(der_view1412 *source, const uint8_t *expected, size_t bytes) {
    der_view1412 value;
    return der_take1412(source, 6, &value) && value.bytes == bytes &&
           !memcmp(value.p, expected, bytes);
}

static int der_sha2561412(der_view1412 *source) {
    static const uint8_t sha256[] = {0x60, 0x86, 0x48, 1, 0x65, 3, 4, 2, 1};
    der_view1412 algorithm, parameter;
    return der_take1412(source, 0x30, &algorithm) &&
           der_oid1412(&algorithm, sha256, sizeof(sha256)) &&
           (!algorithm.bytes || (der_take1412(&algorithm, 5, &parameter) &&
             !parameter.bytes && !algorithm.bytes));
}

int appx_read_signature1412(const void *p7x, size_t bytes, appx_signature1412 *signature) {
    static const uint8_t signed_data[] = {0x2a, 0x86, 0x48, 0x86, 0xf7, 0x0d, 1, 7, 2};
    static const uint8_t indirect[] = {0x2b, 6, 1, 4, 1, 0x82, 0x37, 2, 1, 4};
    if (!p7x || !signature || bytes < 4 || memcmp(p7x, "PKCX", 4)) return 0;
    der_view1412 input = {(const uint8_t *)p7x + 4, bytes - 4};
    der_view1412 outer, wrapper, sequence, version, algorithms, content, indirect_data;
    if (!der_take1412(&input, 0x30, &outer) || input.bytes ||
        !der_oid1412(&outer, signed_data, sizeof(signed_data)) ||
        !der_take1412(&outer, 0xa0, &wrapper) || outer.bytes ||
        !der_take1412(&wrapper, 0x30, &sequence) || wrapper.bytes ||
        !der_take1412(&sequence, 2, &version) || version.bytes != 1 || version.p[0] != 1 ||
        !der_take1412(&sequence, 0x31, &algorithms) ||
        !der_sha2561412(&algorithms) || algorithms.bytes ||
        !der_take1412(&sequence, 0x30, &content) ||
        !der_oid1412(&content, indirect, sizeof(indirect)) ||
        !der_take1412(&content, 0xa0, &wrapper) || content.bytes ||
        !der_take1412(&wrapper, 0x30, &indirect_data) || wrapper.bytes) return 0;
    der_view1412 signed_content = indirect_data;
    der_view1412 subject, digest_info, table;
    if (!der_take1412(&indirect_data, 0x30, &subject) ||
        !der_take1412(&indirect_data, 0x30, &digest_info) || indirect_data.bytes ||
        !der_sha2561412(&digest_info) || !der_take1412(&digest_info, 4, &table) ||
        digest_info.bytes || (table.bytes != 148 && table.bytes != 184) ||
        memcmp(table.p, "APPX", 4)) return 0;
    der_view1412 certificates, signers;
    if (!der_take1412(&sequence, 0xa0, &certificates) || !certificates.bytes ||
        !der_take1412(&sequence, 0x31, &signers) || !signers.bytes || sequence.bytes) return 0;
    *signature = (appx_signature1412){
        table.p, signed_content.p, signers.p, certificates.p,
        table.bytes, signed_content.bytes, signers.bytes, certificates.bytes
    };
    return 1;
}

int appx_read_signer1412(const appx_signature1412 *signature, appx_signer1412 *signer) {
    static const uint8_t indirect[] = {0x2b, 6, 1, 4, 1, 0x82, 0x37, 2, 1, 4};
    static const uint8_t content_type[] = {0x2a, 0x86, 0x48, 0x86, 0xf7, 0x0d, 1, 9, 3};
    static const uint8_t message_digest[] = {0x2a, 0x86, 0x48, 0x86, 0xf7, 0x0d, 1, 9, 4};
    static const uint8_t rsa[] = {0x2a, 0x86, 0x48, 0x86, 0xf7, 0x0d, 1, 1, 1};
    if (!signature || !signer || !signature->signers || !signature->signed_content) return 0;
    der_view1412 input = {signature->signers, signature->signer_bytes};
    der_view1412 signer_info, version, id, attrs, algorithm, parameter, encrypted, unsigned_attrs;
    if (!der_take1412(&input, 0x30, &signer_info) || input.bytes ||
        !der_take1412(&signer_info, 2, &version) || version.bytes != 1 || version.p[0] != 1 ||
        !der_take1412(&signer_info, 0x30, &id) || !id.bytes || !der_sha2561412(&signer_info))
        return 0;
    const uint8_t *attrs_tlv = signer_info.p;
    size_t remaining = signer_info.bytes;
    if (!der_take1412(&signer_info, 0xa0, &attrs)) return 0;
    size_t encoded = remaining - signer_info.bytes;
    if (!der_take1412(&signer_info, 0x30, &algorithm) ||
        !der_oid1412(&algorithm, rsa, sizeof(rsa)) ||
        (algorithm.bytes && (!der_take1412(&algorithm, 5, &parameter) ||
                             parameter.bytes || algorithm.bytes)) ||
        !der_take1412(&signer_info, 4, &encrypted) || !encrypted.bytes ||
        (signer_info.bytes && (!der_take1412(&signer_info, 0xa1, &unsigned_attrs) ||
                               signer_info.bytes))) return 0;
    unsigned required = 0;
    while (attrs.bytes) {
        der_view1412 attr, oid, values, digest;
        if (!der_take1412(&attrs, 0x30, &attr) || !der_take1412(&attr, 6, &oid) ||
            !der_take1412(&attr, 0x31, &values) || attr.bytes || !values.bytes) return 0;
        if (oid.bytes == sizeof(content_type) && !memcmp(oid.p, content_type, oid.bytes)) {
            if ((required & 1) || !der_oid1412(&values, indirect, sizeof(indirect)) || values.bytes)
                return 0;
            required |= 1;
        } else if (oid.bytes == sizeof(message_digest) && !memcmp(oid.p, message_digest, oid.bytes)) {
            if ((required & 2) || !der_take1412(&values, 4, &digest) || values.bytes ||
                digest.bytes != 32 || !sha_matches1412(signature->signed_content,
                                                        signature->content_bytes, digest.p)) return 0;
            required |= 2;
        }
    }
    appx_signer1412 parsed = {id.p, encrypted.p, id.bytes, encrypted.bytes, {0}};
    engine_sha256_context hash;
    static const uint8_t set_tag = 0x31;
    engine_sha256_init(&hash);
    if (required != 3 || !engine_sha256_update(&hash, &set_tag, 1) ||
        !engine_sha256_update(&hash, attrs_tlv + 1, encoded - 1) ||
        !engine_sha256_final(&hash, parsed.attributes_sha256)) return 0;
    *signer = parsed;
    return 1;
}

static int same_der1412(der_view1412 a, der_view1412 b) {
    return a.bytes == b.bytes && !memcmp(a.p, b.p, a.bytes);
}

static int rsa_integer1412(der_view1412 *input, der_view1412 *integer) {
    if (!der_take1412(input, 2, integer) || !integer->bytes || (integer->p[0] & 128)) return 0;
    if (!integer->p[0]) {
        if (integer->bytes < 2 || !(integer->p[1] & 128)) return 0;
        ++integer->p;
        --integer->bytes;
    }
    return 1;
}

static int certificate_rsa1412(der_view1412 certificate, der_view1412 issuer_id,
                               der_view1412 serial_id, br_rsa_public_key *key) {
    static const uint8_t rsa[] = {0x2a, 0x86, 0x48, 0x86, 0xf7, 0x0d, 1, 1, 1};
    der_view1412 tbs, version, serial, algorithm, issuer, validity, subject, spki;
    if (!der_take1412(&certificate, 0x30, &tbs)) return -1;
    (void)der_take1412(&tbs, 0xa0, &version);
    if (!der_take1412(&tbs, 2, &serial) || !der_take1412(&tbs, 0x30, &algorithm) ||
        !der_take1412(&tbs, 0x30, &issuer)) return -1;
    if (!same_der1412(issuer, issuer_id) || !same_der1412(serial, serial_id)) return 0;
    der_view1412 bits, pkcs1, modulus, exponent, parameter;
    if (!der_take1412(&tbs, 0x30, &validity) || !der_take1412(&tbs, 0x30, &subject) ||
        !der_take1412(&tbs, 0x30, &spki) || !der_take1412(&spki, 0x30, &algorithm) ||
        !der_oid1412(&algorithm, rsa, sizeof(rsa)) ||
        (algorithm.bytes && (!der_take1412(&algorithm, 5, &parameter) ||
                             parameter.bytes || algorithm.bytes)) ||
        !der_take1412(&spki, 3, &bits) || spki.bytes || !bits.bytes || bits.p[0]) return -1;
    ++bits.p;
    --bits.bytes;
    if (!der_take1412(&bits, 0x30, &pkcs1) || bits.bytes ||
        !rsa_integer1412(&pkcs1, &modulus) || !rsa_integer1412(&pkcs1, &exponent) ||
        pkcs1.bytes || modulus.bytes < 256 || modulus.bytes > 512 || exponent.bytes > 8) return -1;
    *key = (br_rsa_public_key){
        (unsigned char *)modulus.p, modulus.bytes, (unsigned char *)exponent.p, exponent.bytes
    };
    return 1;
}

int appx_verify_rsa1412(const appx_signature1412 *signature,
                        const uint8_t **certificate, size_t *certificate_bytes) {
    static const uint8_t sha256[] = {9, 0x60, 0x86, 0x48, 1, 0x65, 3, 4, 2, 1};
    appx_signer1412 signer;
    if (!certificate || !certificate_bytes || !appx_read_signer1412(signature, &signer) ||
        !signature->certificates) return 0;
    der_view1412 id = {signer.issuer_and_serial, signer.issuer_and_serial_bytes};
    der_view1412 issuer, serial;
    if (!der_take1412(&id, 0x30, &issuer) || !der_take1412(&id, 2, &serial) ||
        !serial.bytes || id.bytes) return 0;
    der_view1412 chain = {signature->certificates, signature->certificate_bytes};
    const uint8_t *selected = NULL;
    size_t selected_bytes = 0;
    br_rsa_public_key key;
    while (chain.bytes) {
        der_view1412 entry, encoded = chain;
        if (!der_take1412(&chain, 0x30, &entry)) return 0;
        int result = certificate_rsa1412(entry, issuer, serial, &key);
        if (result < 0 || (result && selected)) return 0;
        if (result) {
            selected = encoded.p;
            selected_bytes = encoded.bytes - chain.bytes;
        }
    }
    uint8_t actual[32];
    if (!selected || !br_rsa_i31_pkcs1_vrfy(signer.rsa_signature, signer.rsa_signature_bytes,
                                            sha256, sizeof(actual), &key, actual) ||
        memcmp(actual, signer.attributes_sha256, sizeof(actual))) return 0;
    *certificate = selected;
    *certificate_bytes = selected_bytes;
    return 1;
}

static const char *subject_attribute1412(der_view1412 oid) {
    static const char *const x500[] = {
        [3] = "CN", [4] = "SN", [5] = "SERIALNUMBER", [6] = "C", [7] = "L",
        [8] = "S", [9] = "STREET", [10] = "O", [11] = "OU", [12] = "T",
        [42] = "G", [43] = "I"
    };
    static const uint8_t email[] = {0x2a, 0x86, 0x48, 0x86, 0xf7, 0x0d, 1, 9, 1};
    static const uint8_t domain[] = {9, 0x92, 0x26, 0x89, 0x93, 0xf2, 0x2c, 0x64, 1, 0x19};
    if (oid.bytes == 3 && oid.p[0] == 0x55 && oid.p[1] == 4 &&
        oid.p[2] < sizeof(x500) / sizeof(*x500)) return x500[oid.p[2]];
    if (oid.bytes == sizeof(email) && !memcmp(oid.p, email, sizeof(email))) return "E";
    if (oid.bytes == sizeof(domain) && !memcmp(oid.p, domain, sizeof(domain))) return "DC";
    return NULL;
}

static int publisher_text1412(const char **publisher, const char *expected) {
    while (*expected && **publisher == *expected) { ++*publisher; ++expected; }
    return !*expected;
}

static int publisher_rdn1412(der_view1412 rdn, const char **publisher) {
    der_view1412 attribute, oid, value;
    if (!der_take1412(&rdn, 0x30, &attribute) || rdn.bytes ||
        !der_take1412(&attribute, 6, &oid) || !attribute.bytes) return 0;
    const char *label = subject_attribute1412(oid);
    unsigned tag = attribute.p[0];
    if (!label || (tag != 12 && tag != 19 && tag != 22) ||
        !der_take1412(&attribute, tag, &value) || attribute.bytes || !value.bytes ||
        !publisher_text1412(publisher, label) || !publisher_text1412(publisher, "=")) return 0;
    int quotes = value.p[0] == ' ' || value.p[value.bytes - 1] == ' ';
    for (size_t i = 0; i < value.bytes; ++i) {
        unsigned c = value.p[i];
        if (c < 32 || c >= 127) return 0;
        if (c == ',' || c == '+' || c == '=' || c == '"' || c == ';' ||
            c == '<' || c == '>' || c == '#') quotes = 1;
    }
    if (quotes) {
        if (**publisher != '"') return 0;
        ++*publisher;
    }
    for (size_t i = 0; i < value.bytes; ++i) {
        if ((uint8_t)**publisher != value.p[i]) return 0;
        ++*publisher;
        if (quotes && value.p[i] == '"') {
            if (**publisher != '"') return 0;
            ++*publisher;
        }
    }
    if (quotes) {
        if (**publisher != '"') return 0;
        ++*publisher;
    }
    return 1;
}

static int certificate_publisher1412(const uint8_t *certificate, size_t bytes,
                                     const char *publisher) {
    if (!publisher || !*publisher) return 0;
    der_view1412 input = {certificate, bytes}, outer, tbs, ignored, subject;
    if (!der_take1412(&input, 0x30, &outer) || input.bytes ||
        !der_take1412(&outer, 0x30, &tbs)) return 0;
    (void)der_take1412(&tbs, 0xa0, &ignored);
    if (!der_take1412(&tbs, 2, &ignored) || !der_take1412(&tbs, 0x30, &ignored) ||
        !der_take1412(&tbs, 0x30, &ignored) || !der_take1412(&tbs, 0x30, &ignored) ||
        !der_take1412(&tbs, 0x30, &subject)) return 0;
    der_view1412 rdns[32];
    unsigned count = 0;
    while (subject.bytes) {
        if (count == sizeof(rdns) / sizeof(*rdns) ||
            !der_take1412(&subject, 0x31, &rdns[count])) return 0;
        ++count;
    }
    if (!count) return 0;
    while (count) {
        if (!publisher_rdn1412(rdns[--count], &publisher) ||
            (count && !publisher_text1412(&publisher, ", "))) return 0;
    }
    return !*publisher;
}

int appx_check_signature_policy1412(const void *data, size_t bytes, const char *publisher,
                                     void *envelope, size_t envelope_capacity,
                                     void *scratch, size_t capacity,
                                     const uint8_t (*pins)[32], size_t pin_count, uint64_t utc) {
    if (pin_count && !pins) return -1;
    appx_archive1412 archive;
    if (!appx_open1412(&archive, data, bytes) || archive.remaining > 256) return -1;
    while (archive.remaining) {
        appx_member1412 member;
        if (!appx_next1412(&archive, &member)) return -1;
        if (!member_named1412(&member, "AppxSignature.p7x")) continue;
        appx_signature1412 signature;
        const uint8_t *certificate;
        size_t certificate_bytes;
        if (!appx_extract1412(&member, envelope, envelope_capacity) ||
            !appx_read_signature1412(envelope, member.bytes, &signature) ||
            !appx_verify_rsa1412(&signature, &certificate, &certificate_bytes) ||
            !certificate_publisher1412(certificate, certificate_bytes, publisher) ||
            !appx_verify_signed_records1412(data, bytes, signature.digest_table,
                                           signature.digest_bytes, scratch, capacity)) return -1;
        for (size_t i = 0; i < pin_count; ++i)
            if (appx_trust_leaf1412(certificate, certificate_bytes, pins[i], utc)) return 2;
        return 1;
    }
    return 0;
}

int appx_check_signature1412(const void *data, size_t bytes, const char *publisher,
                              void *envelope, size_t envelope_capacity,
                              void *scratch, size_t capacity) {
    return appx_check_signature_policy1412(data, bytes, publisher, envelope, envelope_capacity,
                                           scratch, capacity, NULL, 0, 0);
}

static int certificate_time1412(der_view1412 *validity, uint64_t *utc) {
    der_view1412 time;
    unsigned short_year = validity->bytes && validity->p[0] == 0x17;
    if (!der_take1412(validity, short_year ? 0x17 : 0x18, &time) ||
        time.bytes != (short_year ? 13u : 15u) || time.p[time.bytes - 1] != 'Z') return 0;
    size_t fields[6];
    for (unsigned i = 0; i < 6; ++i) {
        size_t length = i || short_year ? 2 : 4;
        if (!xml_size1412((xml_value1412){time.p, length}, &fields[i])) return 0;
        time.p += length;
    }
    if (short_year) fields[0] += fields[0] < 50 ? 2000 : 1900;
    static const unsigned days[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    size_t year = fields[0], month = fields[1];
    if (!year || !month || month > 12 || !fields[2] || fields[3] > 23 ||
        fields[4] > 59 || fields[5] > 59) return 0;
    unsigned leap = !(year % 4) && ((year % 100) || !(year % 400));
    if (fields[2] > days[month - 1] + (month == 2 && leap)) return 0;
    *utc = year;
    for (unsigned i = 1; i < 6; ++i) *utc = *utc * 100 + fields[i];
    return 1;
}

static int code_signing_usage1412(der_view1412 extensions) {
    static const uint8_t eku[] = {0x55, 0x1d, 0x25};
    static const uint8_t ku[] = {0x55, 0x1d, 0x0f};
    static const uint8_t code_signing[] = {0x2b, 6, 1, 5, 5, 7, 3, 3};
    der_view1412 list;
    if (!der_take1412(&extensions, 0x30, &list) || extensions.bytes) return 0;
    unsigned seen = 0;
    while (list.bytes) {
        der_view1412 entry, oid, critical, value;
        if (!der_take1412(&list, 0x30, &entry) || !der_take1412(&entry, 6, &oid)) return 0;
        if (der_take1412(&entry, 1, &critical) &&
            (critical.bytes != 1 || critical.p[0] != 0xff)) return 0;
        if (!der_take1412(&entry, 4, &value) || entry.bytes) return 0;
        if (oid.bytes == sizeof(eku) && !memcmp(oid.p, eku, sizeof(eku))) {
            der_view1412 usages, usage;
            if ((seen & 1) || !der_take1412(&value, 0x30, &usages) || value.bytes) return 0;
            unsigned codes = 0;
            while (usages.bytes) {
                if (!der_take1412(&usages, 6, &usage)) return 0;
                if (usage.bytes == sizeof(code_signing) &&
                    !memcmp(usage.p, code_signing, sizeof(code_signing))) ++codes;
            }
            if (codes != 1) return 0;
            seen |= 1;
        } else if (oid.bytes == sizeof(ku) && !memcmp(oid.p, ku, sizeof(ku))) {
            der_view1412 bits;
            if ((seen & 2) || !der_take1412(&value, 3, &bits) || value.bytes ||
                bits.bytes < 2 || bits.p[0] > 7 || !(bits.p[1] & 0x80)) return 0;
            seen |= 2;
        }
    }
    return !!(seen & 1);
}

int appx_trust_leaf1412(const void *certificate, size_t bytes,
                        const uint8_t fingerprint[32], uint64_t utc) {
    if (!certificate || !bytes || !fingerprint || !utc ||
        !sha_matches1412(certificate, bytes, fingerprint)) return 0;
    der_view1412 input = {certificate, bytes}, outer, tbs, ignored, validity, extensions;
    if (!der_take1412(&input, 0x30, &outer) || input.bytes ||
        !der_take1412(&outer, 0x30, &tbs) || !der_take1412(&tbs, 0xa0, &ignored) ||
        !der_take1412(&tbs, 2, &ignored) || !der_take1412(&tbs, 0x30, &ignored) ||
        !der_take1412(&tbs, 0x30, &ignored) || !der_take1412(&tbs, 0x30, &validity)) return 0;
    uint64_t from, until;
    if (!certificate_time1412(&validity, &from) || !certificate_time1412(&validity, &until) ||
        validity.bytes || utc < from || utc > until ||
        !der_take1412(&tbs, 0x30, &ignored) || !der_take1412(&tbs, 0x30, &ignored)) return 0;
    (void)der_take1412(&tbs, 0x81, &ignored);
    (void)der_take1412(&tbs, 0x82, &ignored);
    return der_take1412(&tbs, 0xa3, &extensions) && !tbs.bytes &&
           code_signing_usage1412(extensions);
}
