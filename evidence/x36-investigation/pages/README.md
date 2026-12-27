# X36.1 · Private i386 page protection

[Guest observations and reproduction steps](qa/README.md) · [Tested source](https://github.com/enginsoysal/engacer-os/tree/e54a5e430a047311fd659231b88c86632b0bee1c) · [Static import inventory](inventory361.json)

Diagnostic ISO SHA-256 `094d2827d9e2c3f53cf40e832f94bcda8201a1a128ca66b000d889f9e82e5928`. X35 remains the current release.

The 32-bit VirtualProtect implementation accepts read-only, read-write and execute-read modes on committed pages of a single private VirtualAlloc reservation. Writable main image data sections permit read-only and read-write. Other ranges and combined write/execute are refused. This subset follows the [Windows VirtualProtect contract](https://learn.microsoft.com/en-us/windows/win32/api/memoryapi/nf-memoryapi-virtualprotect) for first-page output and reservation boundaries.

A clean QEMU installation and two separate disk clones produced 39 probe records and a separate Firefox observation. The probe observed eight accepted transitions and nine refusals. Five transfers to protected pages were refused. QEMU independently showed the changing write bit and unaffected neighbor. No code ran on the data pages. The QEMU memory summary cannot prove instruction execution. Offline verification rejected 244 changed probe observations and seven changes to the Firefox evidence. No spontaneous storage error 1117 was observed in three logs.

The original Firefox MSI still stopped at preview with status 50. The guest selected the deferred action without executing it. The host parser independently rejects the initial writable executable sections. Changes after process start cannot resolve this admission constraint. The first helper still lacks MSVCRT.free. The nested installer lacks 144 of 165 static system bindings. Neither count establishes runtime compatibility.

The first candidate exceeded the live low-memory limit by 972 bytes. The tested kernel allocates the MSI batch move snapshot on demand and releases it on success and failure. This removes a permanent 64 KiB buffer and introduces a temporary contiguous allocation of up to 16 pages. Allocation failure returns error 8 before any transaction changes. The independent RAM-disk test includes a deliberate 1117.

Run the following from the development branch with Python 3.12 and clang. Host tests use simulated page tables or a RAM disk. The guest verification rechecks saved observations.

~~~text
python -B evidence/x36-investigation/pages/host.py
python -B evidence/x36-investigation/pages/move.py
python -B evidence/x36-investigation/pages/qa/verify.py
python -B tests/m14/x22_host.py
python -B tests/m14/x26_host.py PATH_TO_FASMW17335_ZIP
~~~
