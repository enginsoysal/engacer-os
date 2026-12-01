#ifndef ENGINE_WIN_MSI_COMMAND1412_H
#define ENGINE_WIN_MSI_COMMAND1412_H

#include <engine/base.h>

/* Parse the requested installer action. The receiver still has to resolve
 * the package path and authorize it for the parent's installation owner. */
typedef struct {
    char package[256];
    char properties[512];
    unsigned property_bytes, property_count, quiet, no_restart;
} win_msi_command1412;

static inline unsigned win_msi_lower1412(unsigned c) {
    return c >= 'A' && c <= 'Z' ? c + ('a' - 'A') : c;
}

static inline int win_msi_option1412(const char *token, const char *expected) {
    while (*token && win_msi_lower1412((unsigned char)*token) == (unsigned char)*expected) {
        ++token;
        ++expected;
    }
    return !*token && !*expected;
}

static inline int win_msi_token1412(const char **input, char out[256]) {
    const char *p = *input;
    while (*p == ' ' || *p == '\t') ++p;
    if (!*p) return 0;
    unsigned quoted = 0, bytes = 0;
    while (*p && (quoted || (*p != ' ' && *p != '\t'))) {
        unsigned slashes = 0;
        while (*p == '\\') { ++slashes; ++p; }
        if (*p == '"') {
            for (unsigned i = 0; i < slashes / 2; ++i) {
                if (bytes == 255) return -1;
                out[bytes++] = '\\';
            }
            if (slashes & 1) {
                if (bytes == 255) return -1;
                out[bytes++] = '"';
            } else quoted ^= 1;
            ++p;
            continue;
        }
        while (slashes--) {
            if (bytes == 255) return -1;
            out[bytes++] = '\\';
        }
        if (!*p || (!quoted && (*p == ' ' || *p == '\t'))) break;
        unsigned c = (unsigned char)*p++;
        if (bytes == 255 || c < 32 || c >= 127) return -1;
        out[bytes++] = (char)c;
    }
    if (quoted) return -1;
    out[bytes] = 0;
    *input = p;
    return 1;
}

static inline int win_msi_property1412(win_msi_command1412 *command, const char *token) {
    unsigned name = 0;
    while (token[name] && token[name] != '=') {
        unsigned c = (unsigned char)token[name];
        if (!((c >= 'A' && c <= 'Z') || c == '_' ||
              (name && c >= '0' && c <= '9'))) return 0;
        ++name;
    }
    if (!name || name > 72 || token[name] != '=') return 0;
    for (unsigned at = 0; at < command->property_bytes;) {
        const char *previous = command->properties + at;
        unsigned same = 0, length = 0;
        while (previous[same] && token[same] == previous[same]) ++same;
        if (same > name) return 0;
        while (previous[length]) ++length;
        at += length + 1;
    }
    unsigned bytes = name + 1;
    while (token[bytes]) ++bytes;
    if (++bytes > sizeof(command->properties) - command->property_bytes) return 0;
    memcpy(command->properties + command->property_bytes, token, bytes);
    command->property_bytes += bytes;
    ++command->property_count;
    return 1;
}

static inline int win_msi_install_command1412(const char *line, size_t capacity,
                                              win_msi_command1412 *command) {
    if (!line || !command || !capacity || capacity > 1200) return 0;
    size_t size = 0;
    while (size < capacity && line[size]) ++size;
    if (size == capacity) return 0;
    win_msi_command1412 parsed = {0};
    char token[256];
    if (win_msi_token1412(&line, token) != 1) return 0;
    const char *leaf = token;
    for (unsigned i = 0; token[i]; ++i)
        if (token[i] == '\\' || token[i] == '/') leaf = token + i + 1;
    if (!win_msi_option1412(leaf, "msiexec.exe") && !win_msi_option1412(leaf, "msiexec"))
        return 0;
    int next;
    while ((next = win_msi_token1412(&line, token)) > 0) {
        if (token[0] == '/' || token[0] == '-') {
            const char *option = token + 1;
            if (win_msi_option1412(option, "i") || win_msi_option1412(option, "package")) {
                if (parsed.package[0] || win_msi_token1412(&line, parsed.package) != 1) return 0;
                unsigned bytes = 0;
                while (parsed.package[bytes]) ++bytes;
                if (bytes <= 4 || !win_msi_option1412(parsed.package + bytes - 4, ".msi"))
                    return 0;
            } else if (win_msi_option1412(option, "quiet") || win_msi_option1412(option, "qn")) {
                if (parsed.quiet++) return 0;
            } else if (win_msi_option1412(option, "norestart")) {
                if (parsed.no_restart++) return 0;
            } else return 0;
        } else if (!win_msi_property1412(&parsed, token)) return 0;
    }
    if (next < 0 || !parsed.package[0]) return 0;
    *command = parsed;
    return 1;
}

#endif
