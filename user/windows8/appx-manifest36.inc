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

static int read_desktop_manifest36(const void *data, size_t bytes, appx_identity1412 *identity,
                             char executable[208], appx_dependencies1412 *dependencies, char *app_id) {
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
                if (app_id && xml_equals1412(key, "Id")) {
                    if (*app_id || !value.length || value.length > 64) return 0;
                    for (size_t j=0; j<value.length; ++j) {
                        unsigned c=value.p[j];
                        if (!((c>='0'&&c<='9')||(c>='a'&&c<='z')||(c>='A'&&c<='Z')||c=='.')) return 0;
                        app_id[j]=(char)c;
                    }
                    app_id[value.length]=0;
                }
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

static unsigned fold_path1412(unsigned c) {
    return c >= 'A' && c <= 'Z' ? c + ('a' - 'A') : c;
}

static int archive_name_equal1412(const uint8_t *a, const uint8_t *b, unsigned bytes) {
    for (unsigned i = 0; i < bytes; ++i)
        if (fold_path1412(a[i]) != fold_path1412(b[i])) return 0;
    return 1;
}
