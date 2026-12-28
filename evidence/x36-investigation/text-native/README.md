# X36 · Native text conversion and file time comparison

**Open investigation.** No release ISO. These tests run purpose-built x86 and x64 applications on developer disks. They do not execute Firefox. X35 remains the download.

## What changed

- f9dfa273 shares the scalar conversion code in include/engine/wintext36.h. Native PE32 validates guest addresses and handles page crossings in kernel/windows8/pe32_text36.inc. The x64 runtime uses user/windows8/codepage147.inc. The two calling conventions still have their own adapters.
- Added i386 bindings for MultiByteToWideChar, WideCharToMultiByte, lstrcpyW, lstrcatW, lstrcmpW and CompareFileTime. The supported encoding profile includes explicit UTF-8 and CP1252. It is not a full implementation of Windows localization or code pages. The comparison of wide strings is ordinal.
- 743cc997 changes the CP1252 output flag when a short destination stops conversion. The flag includes substitution of the first character that did not fit. The host regression checks both flag values and adjacent bytes.
- [Static inventory](coverage.md) compares the original 144 missing names with x64 registrations. Of 117 matches, 20 now have i386 bindings and 97 remain unresolved. Another 27 lack matching x64 registrations in this scan. The nested installer has 41 of 165 direct bindings. Five of the six additions occur in that inventory. The outer helper has all five direct names but requests a writable executable section, so admission still fails. No change to execution policy.

## Host reproduction

Run with the project build environment in the source checkout. The inventory and layout checks require the original binaries corresponding to the logged hashes. The earlier regression group ran on f9dfa273. The shared suite ran again on 743cc997.

    python -B tests/m14/codepage147_host.py
    python -B tests/m14/x36_shared.py
    python -B tests/m14/x36_crt_imports.py --inventory FIREFOX_WRAPPED_EXE NESTED_SETUP_EXE
    python -B tests/m14/x36_native_layout.py FIREFOX_WRAPPED_EXE THUNDERBIRD_WRAPPED_EXE
    python -B tests/m14/x36_fixed_native.py
    python -B tests/m14/x36_directory.py
    python -B tests/m14/x21_host.py
    python -B tests/m14/x25_host.py
    python -B tests/m14/x26_host.py fasmw17335.zip
    python -B tests/m14/x29_host.py

The codec suite recorded 25,319 checks including comparisons against Python replacement decoding for 1,024 seeded random byte strings and five fixed malformed inputs. The host adapter harness simulates guest memory and rejected all 14 mutated implementations. Replay of a changed result record in the guest evidence is a separate test of the verifier.

## Independent QEMU results

Same two MSI files, application hashes, reference, probe source and 149 inputs per architecture in both runs. The reviewer compared every row including return, last error, substitution flag and output buffer. Each run used a separate installed-disk boot per architecture. See [baseline](before/README.md) and [retest](after/README.md) for reproduction and limits.

| Exact matches out of 149 | Before f9dfa273 | After 743cc997 |
|---|---:|---:|
| x86 vs x64 | 145 | 149 |
| x86 vs Python model | 145 | 149 |
| x64 vs Python model | 149 | 149 |
| x86 vs recorded Windows x64 | 132 | 136 |
| x64 vs recorded Windows x64 | 136 | 136 |

All four CP1252 short-buffer flag mismatches were corrected. The x64 report was byte-identical across builds. The verifier detected nine changed observations per architecture per build, 36 total. No 1117 signature appeared in the four runs. These are small application tests, not storage stress tests.

**Windows equivalence failed.** [The remaining 13 differences](after/comparison.json) include 11 failed conversions with the same error 1113 but different bytes inside the destination. The UTF-8 default-argument case failed with error 87 in Engacer whereas the Windows host accepted the call. A non-ASCII comparison returned the opposite sign. The measured Windows host is one x64 system and locale. No claim is made for all Windows versions or 32-bit Windows.

From this directory run:

    python -B compare.py
    python -B compare.py --windows

The first checks the recorded SHA-256 files, both guest verifiers, identical fixtures and the specific regression. The second additionally checks exact Windows agreement and currently exits 1. Neither command starts a new guest.

The original installer remains blocked. Native helper execution, complete installation, cancellation, recovery, isolation, cold-start application launch and final ISO acceptance remain outstanding.
