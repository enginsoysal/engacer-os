# X36.10 partial result · private fixed PE32 mappings

The installed kernel at c4f2d7a97d77a47d96a744d54ecdd13f645805c5 can select the preferred image base for a PE32 file without relocations if its entire image fits the private linker reservation [0x400000, 0x580000). The image range is recorded per process. Other mappings retain the old loader rules. Setup media has no such reservation. See kernel/windows8/process.c and pe32_1410.inc, pe32_apis1410.inc and pe32_inspect20.inc in that directory.

## Host reproduction

Run from the root at 82b9b5c5 on Windows with Python 3, clang and lld-link. Use the original Binary.WrappedExe files identified in x36_native_layout.log.

    python -B tests/m14/x36_fixed_native.py
    python -B tests/m14/x36_native_layout.py FIREFOX_STREAM THUNDERBIRD_STREAM
    python -B tests/m14/x20_mapping.py
    python -B tests/m14/x21_host.py
    python -B tests/m14/x31_host.py

Read the corresponding logs. The new host test exercises installed and setup policies with a linked i386 image, simulated pages and the implementation of user_range8. It detects five deliberately faulty variants. X20 compared two relocated images with independent expected bytes and permissions and detected nine faults. X21 now exercises the current standalone startup path as well as child startup. Its old parent requirement was obsolete. It found eleven faults. X31 found seventeen faults in a simulated setup environment. None of these host results establishes real CPU execution, full process isolation or installer success.

## Remaining blocks

Firefox and Thunderbird helpers both prefer 0x400000 and have no base relocations. Both still fail format admission. Their first two sections request writable executable memory. The native loader also rejects delay imports (directory 13), and the native i386 import table lacks MSVCRT.dll free. This change does not add a runtime, interpreter, vendor exception or writable executable mapping. No X36 ISO or Firefox installation claim.

## Independent QEMU runs

See [original baseline](baseline/README.md) for two boots and [changed kernel](qemu/README.md) for four boots. These used cloned installations, not installation media. The fixed-address probe produced 39 matching records twice. The first run missed one user mapping. The repeat captured all four. The out-of-window control installed but did not launch. Firefox review returned 50. Only staging and cleanup were observed. No 1117 signature appeared in the six captured boot logs.

Run python -B faults36.py in this folder to check both manifests, replay the original verifiers and challenge them with temporary copies. Each log was independently injected with decimal and hexadecimal I/O error markers. Each binary result was corrupted by one bit. All 15 altered copies were rejected. See faults.log. These are evidence controls, not injected physical disk failures.
