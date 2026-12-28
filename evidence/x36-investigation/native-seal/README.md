# X36.10 · Native entry of both original i386 installation helpers

**Native entry to the Windows API boundary verified. Installation failed in all trials.** Development kernel ce560cac76f710c854f711fe1a4afea5a738d6bb, installed build 126c7f3b79a2396aae25e66d03248fad. Four QEMU development boots, no release ISO.

## Memory contract

An explicitly started staged i386 root has a separate admission path. The MSI and payload hashes, source, owner and generation checks remain mandatory. The loader derives the allowed mixed extents from the checked PE image. These pages begin writable and non-executable. On a user instruction fetch the kernel removes write permission as it makes that page executable and invalidates the translation. No reversal through VirtualProtect is supported. Normal data, DLLs and ordinary child launches do not acquire this policy. The implementation assumes the current single-CPU user scheduling model. The same page cannot be modified after first execution. This does not implement arbitrary self-modifying programs or guarantee that later installer steps will succeed.

## Independent measurements

The [initial run](qemu/README.md) observed guest events but QMP sampling missed the brief native execution. The [repeat with a QEMU CPU trace](cpu/README.md) used the same build and captured independent instruction addresses and segment mode for both originals. The repository stores filtered observations rather than full machine state. See the kits for input provenance, build hashes, guest disk checks and replay.

| Original MSI | i386 entry | Pages sealed in the initial run | CPU mode in repeat |
|---|---|---|---|
| Firefox | 0x434fa0 | 0x434000, 0x435000 | CPL 3, CS 003b, CS32 |
| Thunderbird | 0x443010 | 0x443000 | CPL 3, CS 003b, CS32 |

The kernel recorded permission bits 0x8000000000000007 changing to 5. QEMU recorded first execution in both images, LoadLibraryA at 0x400002f0 returning a nonzero handle and GetProcAddress at 0x40000200 returning zero, followed by ExitProcess. The helper exited 0 but the overall job failed with code 2. Neither product was registered. This is the X36.11 starting point. The CPU trace alone does not identify the missing export. No 1117 signature appeared in the four guest runs. The two verifiers rejected 22 and 30 changed observations.

## Reproduction

Run from this directory with Python 3.12:

    python -B qemu/verify.py
    python -B cpu/verify.py
    python -B extent/host.py PATH_TO_SOURCE_CHECKOUT

The [55 independent extent checks](extent/README.md) simulate page tables and the invalidation instruction. They include attempted re-sealing, unrelated addresses, permissions and neighboring pages. The [mapping test](../../../tests/m14/x36_seal_mapping.py) checks the real PE parser and mapper against both original streams in simulated memory. The two original files are inputs and are not distributed here.

From the source root:

    python -B tests/m14/x36_seal_mapping.py FIREFOX_STREAM THUNDERBIRD_STREAM
    python -B tests/m14/x36_native_layout.py FIREFOX_STREAM THUNDERBIRD_STREAM
    python -B tests/m14/x36_fixed_native.py
    python -B tests/m14/x18_stage.py
    python -B tests/m14/x20_mapping.py
    python -B tests/m14/x21_host.py
    python -B tests/m14/x26_host.py PATH_TO_FASMW17335_ZIP
    python -B tests/m14/x31_host.py

The initial compilation exceeded the desktop source timeout. The development build script increased the compiler timeout and retained project options. The X20, X26 and X31 mutation selectors needed adjustment after refactoring. The recorded logs are the successful reruns. No new runtime or CPU interpreter was added. QEMU and compiler tools are external test/build tools. The pre-existing dependencies of the rest of Engacer are unchanged.
