# X36.11 · Fixed local memory

Source 4f50b9d077718bc5a52b89e78970747e3f56e24f, build b4262dd80bc806e042ee847b3a9b02fc. Four development boots in QEMU. No observed 1117. No ISO.

[Allocation trials](allocations/README.md) measured fixed LocalAlloc and LocalFree in two processes per architecture, a small recycled block and a multi-page block, neighbor contents, invalid pointers and failure returns. Movable blocks are unsupported. The x86 kernel distinguishes these blocks from CRT allocations. The x64 runtime retains its existing process allocator and is not claimed to distinguish all raw heap origins. 110 altered measurements rejected. Run python -B tests/m14/x22_host.py from the repository root for the simulated memory tests with 21 mutations. An initial mutation left an unused parameter and failed compilation. The revised mutation compiled and failed the intended behavioral check.

[Original MSI helpers](vendor/README.md) reached 14 lookups each. Both stopped at FormatMessageW with job code 2 and no registration. Run python -B allocations/verify.py and python -B vendor/verify.py in this directory to verify saved results.
