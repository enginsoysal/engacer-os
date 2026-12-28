# X36.11 · Synchronization group

**Seven critical-section APIs tested. Installation still fails.** Source 703aea436e56c3874a9e9498ea66ec3433094c18, development build 5897155bed772f720182c32c6b9bb918. No release ISO.

## Measurement

A separate debugger measurement on the preceding build identified the first Firefox lookup as KERNEL32.DLL!LeaveCriticalSection. See [the recorded observation](first-lookup.json). It is a summary, not a replay of the debugger session. The previous QEMU CPU trace independently records a zero result but cannot identify the name. The name was not independently measured on the old Thunderbird build.

The new i386 implementation supplies InitializeCriticalSection, InitializeCriticalSectionAndSpinCount, InitializeCriticalSectionEx, EnterCriticalSection, TryEnterCriticalSection, LeaveCriticalSection and DeleteCriticalSection through the same export table used for static imports. It parks a competing thread on the process-local scheduler queue and retries acquisition on wake. It does not busy-spin on the current single-CPU scheduler. The x64 functions were tested unchanged.

- [First pair](first/README.md). Eight rounds per architecture, including recursion, contention, invalid flags, an unknown export, return codes and memory guards. The external scheduler sample missed the blocked state.
- [Repeat pair](repeat/README.md). Same programs and inputs. Both completed eight more rounds. The external observer captured the competing thread in T142_PARK in both guests. No early acquisition was reported on a partial release. Twenty-two altered reports per architecture per pair were rejected.
- [Original MSI pair](vendor/README.md). Both vendor helpers reached seven GetProcAddress calls, compared with one before this group. Both stopped at the missing kernel32.dll!AreFileApisANSI export. This does not show that they invoked all seven synchronization functions. The separate probes exercise those functions. The overall jobs failed with code 2 and neither product was registered. The verifier rejected 30 altered observations.
- Six QEMU boots. No observed 1117. There were 118 altered records detected across the three kits. A successful process exit does not establish a successful install.

## Replay

From this directory run python -B first/verify.py, python -B repeat/verify.py and python -B vendor/verify.py. Each directory includes its own reproduction notes. From the repository root run python -B tests/m14/ followed by each script name below as a single path:

    python -B tests/m14/x36_critical.py
    python -B tests/m14/x24_host.py
    python -B tests/m14/x25_host.py
    python -B tests/m14/x29_host.py

The isolated host adapter test detected 11 changed implementations. The X24 harness had a stale source selector. It was updated to select current thread/event code, excluding unrelated syscall handlers. Host tests simulate scheduling. They do not replace the guest runs.
