## Engacer OS 2612.16.1

QEMU installed the original 7-Zip x64 MSI and the original OpenTelemetry Collector 0.167.0 x64 MSI (47,947,776 bytes). A separate x64 client in the 7-Zip directory received HTTP 200 from the collector on loopback. The guest disk contained the original MSI, executable and configuration byte for byte. After a cold start the collector was removed. After another boot 7-Zip ran again.

The test client was placed on the stopped guest disk by the harness. It is not part of either package or the ISO. The collector MSI is a separately supplied test input. The test used 512 MiB and RDRAND. The CONN suffix identifies the exact tested media from commit 7848a287.

QEMU powered off with both normal and masked CPU identification. Disk restart and USB installer boot passed. Physical Dell shutdown remains unverified.

**Limits**. CMake failed review on action type 307, so the broader review report remains failed. Firefox support is not established. The collector runs privately at user privilege. Automatic service restart after boot is not implemented. Windows sockets are limited to local IPv4, with process-local UDP. Prometheus scrape and logging errors occurred. The HTTP result covers the health endpoint only.

**Controls**. Corrupt MSI rejection, interrupted transaction recovery and rejection of an executable that never registered as a running service passed. The verifier rejects mutated HTTP status and body. These checks cover this release scenario only.
