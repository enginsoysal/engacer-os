/* Exercise the exact parser shared by the UEFI loader and kernel. */
#include <engine/winbundle147.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    unsigned char raw[48 + 196 + 5 + 1] = {0};
    unsigned char *header = raw + 48;
    const size_t n = sizeof(raw) - 1;
    winbundle147 view;
    memcpy(header, "ENGMS147", 8);
    header[8] = 3;
    header[12] = 5;
    for (unsigned j = 0; j < 5; j++) header[16 + 4*j] = 1;
    if (!winbundle_parse147(raw, n, &view) || view.msi || view.msi_size ||
        view.dll != raw + 244 || view.cmd != raw + n - 1) return 1;
    for (size_t len = 0; len < n; len++)
        if (winbundle_parse147(raw, len, &view)) return 2;
    if (winbundle_parse147(raw, n + 1, &view)) return 3;
    for (unsigned j = 0; j < 36; j++) {
        header[j] ^= 1;
        if (winbundle_parse147(raw, n, &view)) return 4;
        header[j] ^= 1;
    }
    memset(header, 0, 48);
    memcpy(header, "ENGMSI81", 8);
    header[8] = 1;
    if (!winbundle_parse147(raw, 97, &view) || view.msi != raw + 96 ||
        view.msi_size != 1 || view.dll) return 5;
    if (winbundle_parse147(raw, 96, &view)) return 6;
    puts("Accepted runtime-only and legacy MSI framing. Rejected 249 truncations, a trailing byte, 36 header changes and a short legacy MSI.");
    return 0;
}
