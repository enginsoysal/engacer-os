# December 2026 daily x64 app milestones

**[Engacer OS X10 · CMake x64](https://github.com/enginsoysal/engacer-os/releases/tag/x10-cmake-preview)** · [ISO](https://github.com/enginsoysal/engacer-os/releases/download/x10-cmake-preview/EngacerOS-M14LOCAL.iso) · [USB image](https://github.com/enginsoysal/engacer-os/releases/download/x10-cmake-preview/EngacerOS-M14LOCAL-usb.img) · [SHA-256](https://github.com/enginsoysal/engacer-os/releases/download/x10-cmake-preview/SHA256SUMS.txt)

Use a fresh disposable disk. Layout 3 cannot mount layout 2. QEMU installed the original CMake 4.5.1 x64 MSI. After a disk-only restart, a test caller launched cmake.exe and generated a MinGW Makefile and cache. No compilation or Firefox installation was demonstrated. Firefox MSI action 3074 remains unsupported. CMake and Make are separate inputs.

[Report and limits](../roadmap/x10.md) · [B01–B06 and X01–X18 roadmap](../roadmap/independent-os-x64.md) · [Exact build source](https://github.com/enginsoysal/engacer-os/tree/d955f7f28f34e591a9ea4c960c3b5119eb846857) · [Test evidence](https://github.com/enginsoysal/engacer-os/tree/9f9ad216fb772c247a3455a1a9de56a0336a7e84/evidence/x10)

## December schedule and historical results

The goal is an Engacer OS native environment for original Windows AMD64 apps:
each app owns its directory, DLLs, registry, runtime copies, helpers, temporary
files and installation state. Identical names in apps A and B resolve to
independent contents and backing. No dependency sharing, global mutable app
registry, hard-link/reflink deduplication or shared app-code pages.

This plan is a daily work queue, not a promise that every item will pass in one
day or that all M14 functionality will be complete by 31 December. Each daily
session is capped at 4-6 hours. A milestone passes only when its behavior and
negative cases pass on a build identified by commit, build ID and media hash.
If an implementation gap takes longer, keep the same target open and split the
next correction into another `.XX` revision. Do not mark a finding as a win.

Scope for this month is native x64 apps and x64 app dependencies. Standalone
x86 apps and x86 helpers, Win16, DOS, Linux and macOS are outside this plan.
Device-specific x64 dependencies are investigated only where required by the
selected app profile.

## Daily queue

| Revision | Date | One result to prove |
| --- | --- | --- |
| [2612.01](2612-01.md) | Dec 08 | **Passed:** two x64 probes use same DLL/temp/registry names with different contents and separate disk backing; A/B still work after restart. |
| [2612.02](2612-02.md) | Dec 09 | **Passed in QEMU:** synthetic cross-app private backing access was denied. |
| [2612.03](2612-03.md) | Dec 10 | **Passed in QEMU on Dec 11:** ordinary reinstall advanced the durable generation. A controlled transition rejected both old handles and a new process read both resources. |
| [2612.04](2612-04.md) | Dec 11 | **Passed in QEMU:** x64 helpers retained app identity and installation generation. A foreign file read was denied. |
| [2612.05](2612-05.md) | Dec 12 | **Passed in QEMU:** private named DLL search, distinct exports and module references; A returned 126 when its DLL was removed and B still worked. |
| [2612.06](2612-06.md) | Dec 13 | **Passed in QEMU on Dec 12:** separate private DWORDs at the same HKCU key and value name survived a cold boot, with query-only readback for both apps. |
| [2612.07](2612-07.md) | Dec 14 | **Passed in QEMU on Dec 12:** separate Program Files, System32, AppData and Temp backing survived disk-only boot. Foreign file opens were denied; hard-link creation is unsupported. |
| [2612.08](2612-08.md) | Dec 15 | **Passed in QEMU on Dec 13:** removal of A preserved the user document and B’s document, DLL and registry value after cold boot. |
| [2612.09](2612-09.md) | Dec 16 | **Passed in QEMU on Dec 13:** repair restored A's original DLL and export. B retained its DLL hash, registry value and behavior after a cold start. |
| [2612.10](2612-10.md) | Dec 17 | **Passed in QEMU on Dec 13:** A loaded the updated DLL after a cold start. B retained its own DLL, private registry value and native probe behavior. |
| [2612.11](2612-11.md) | Dec 18 | **Passed in QEMU on Dec 13:** removal was unavailable while A had live handles. Both closed handles were rejected, removal then succeeded, and B retained its private state after cold start. |
| [2612.12](2612-12.md) | Dec 19 | **Passed in QEMU on Dec 13:** interrupted MSI recovery preserved B. The ISO and USB image reached Setup with the UEFI loader above 4 GiB. Physical USB retest pending. |
| [2612.13](2612-13.md) | Dec 20 | **Passed in QEMU on Dec 13:** original x64 MSI files and registry values stayed with their AppId after cold boot. The diagnostic USB is ready for the physical Dell retest. |
| [2612.14](2612-14.md) | Dec 21 | **Passed in QEMU on Dec 14:** the original 7-Zip GUI extracted a Windows-attribute ZIP, preserved its bytes and write timestamps, and used its own DLL. |
| 2612.15 | Dec 22 | Resolve a two-DLL dependency chain in A; place a conflicting same-name DLL in B and prove A never binds to B. |
| 2612.16 | Dec 23 | Trigger one required late dependency request from A while B is active; verify correct owner, original error and no false installed state. |
| 2612.17 | Dec 24 | Exercise explicit “Add dependency” targeting for A; test stale/removed target refusal. |
| 2612.18 | Dec 25 | Open a separate installer normally; prove standalone install remains default and dependency targeting is explicit under Advanced. |
| 2612.19 | Dec 26 | Exercise the consented assistance route for a verified missing component; reject an optional-probe failure. |
| 2612.20 | Dec 27 | Run one bounded .NET Framework activation check with a private runtime copy; record exact unsupported activation if it fails. |
| 2612.21 | Dec 28 | Run one bounded modern .NET activation check with a separate private runtime copy and verify A/B runtime backing. |
| 2612.22 | Dec 29 | Start same-named app-owned x64 helper services for A and B; stop/remove A and verify B remains responsive. |
| 2612.23 | Dec 30 | Repeat exact WinUSB transfer and pending-cancel test on the current hashed ISO; keep virtual-device evidence separate from physical USB. |
| 2612.24 | Dec 31 | Run the December x64 regression on one frozen candidate, reconcile every daily result, and publish the next month's bounded backlog. |

The .NET, service, installer and WinUSB items are acceptance targets, not claims
that the current implementation already supports them. If a day exposes a
missing kernel/API contract, the first deliverable is the smallest reproduced
failure and the next `.XX` revision narrows the fix and retest.

## 2612.12 physical UEFI follow-up

A physical USB boot with Secure Boot disabled reached the Engacer OS UEFI
loader and stopped at `loader image size`. Record the machine model, firmware
version, USB creation method and exact media hash. Capture the firmware-reported
loader base and size before changing the loader's 4 GiB range check. Verify the
correction in QEMU and retest the same physical machine using the exact candidate
media. Keep physical boot status pending until that retest reaches Setup.
Secure Boot and Legacy/CSM outcomes are separate from this UEFI test.

The app-owned installation interruption and recovery test remains required.

## 2612.13 physical startup follow-up

The owner-reported Dell USB retest reached the kernel's blue Starting your
system screen, then stopped making visible progress before Setup. Record it
as a successful loader-to-kernel handoff and an incomplete physical boot.

Use a diagnosis USB with visible markers between the initial startup screen
and Setup, including early kernel initialization, storage discovery and USB
input initialization. Verify the markers and unchanged normal startup in QEMU,
then use the marked image on the same Dell in UEFI mode with Secure Boot off.
Record the last visible marker and verify any resulting fix by reaching Setup
on that machine without starting installation.

The original x64 MSI payload and registry ownership test passed in QEMU. The physical Dell retest remains open.

## Daily completion record

For each passed revision, record the source commit, build ID, media SHA-256,
probe/source hashes, exact output, negative cases, resource results and limits.
Keep failures and interrupted runs. Do not publish a release or claim broad
compatibility from synthetic probes. Final public qualification and release
remain later work after the supported x64 app matrix is explicitly bounded.
