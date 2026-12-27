# X36 investigation Â· Firefox installation remains blocked

[X36.2 · PE32 diagnostic and functional controls](interpreter/README.md) · Standalone experiments only. The production MSI path remains blocked.

[X36.1 memory test and updated Firefox result](pages/README.md) â€” one system import remains unresolved in the first helper. The inventory below describes the earlier build.

X35 remains the latest release. This development branch records a failed installation on a blank QEMU guest. The release acceptance requires actual execution, installed files, private registration after a cold boot and failure cleanup. None of those claims follows from reading the MSI.

## Reproduce the baseline

Use the [X35 release](https://github.com/enginsoysal/engacer-os/releases/tag/x35-installer-preview) and the [baseline instructions](baseline/README.md). The original signed Mozilla MSI selects RunInstallNoDir at step 1604. Windows Apps offers temporary staging only. Error 50 is expected on X35. See [the screen](baseline/trial/outcome.png) and [the guest log](baseline/trial/guest.log).

## Development changes

Source bfd207bbe3f8fb0406843f0f12dfda5c479d490d separates the 32 MiB i386 memory slot from the length of the PE file on disk. File offsets remain 32-bit. An unmapped archive does not consume image pages. The [overlay test](overlay.txt) uses a virtual file length and synthetic headers. It does not read a 100 MiB archive. LoadLibraryA now handles ASCII private DLL names through the same resolution and reference tracking as LoadLibraryW. The host dispatcher and DLL tests simulate process memory and callbacks. The MSI preview reports progress and the section conflict for an affected i386 helper. It does not execute type 3074.

## Scope of the import inventory

[Inventory](inventory.json) compares normal static imports with the compiled i386 system resolver. The tool uses ASCII library comparisons and independent PE decoding. It does not test dynamic calls, application DLLs, actual function behavior or the number of functions eventually called. Extract Binary.WrappedExe and the nested setup.exe from the original installer for offline inspection only. Compare both SHA-256 values with the [X15 inventory](https://github.com/enginsoysal/engacer-os/tree/f8f682fbcbd6c52d6c3c196c480e1feb2e746e14/evidence/x15) before drawing conclusions. No extracted program is copied into the test guest.

On Windows with Python 3.12, pefile and clang, run from the source checkout:

~~~text
python -B evidence/x36-investigation/inventory.py PATH_TO_WRAPPED_EXE PATH_TO_SETUP_EXE
python -B tests/m14/x25_host.py
python -B evidence/x36-investigation/gate36.py
clang -Iinclude tests/m14/pe32_overlay36.c -o overlay.exe
overlay.exe
~~~

The first helper requests writable and executable sections and lacks two system imports. The nested installer lacks 144 of 165 static system bindings. Preserve process isolation, memory protections, cancellation and rollback. Staging, inspecting an archive or displaying a browser imitation cannot qualify X36â€“X40.

## Diagnostic guest run

[Independent QA](diagnostic/README.md) Â· [Screenshot](diagnostic/trial/outcome.png) Â· [Serial log](diagnostic/trial/guest.log)

The experimental ISO SHA-256 was 62107a747bc7752a832fb63968c07e334ba92c0b0192bcd62071f89ac99cee69. This ISO is not a release. On a clean guest, the original MSI triggered twenty progress updates while the helper was being read. Reading ended at 100%. Installation did not start. The preview identified writable executable sections and returned error 50. Both UPX0 and UPX1 carry these flags in the original binary. No files appeared in the product tree. No spontaneous 1117 was observed. The verifier rejected 12 changes to the observations. The X35 baseline verifier rejected seven. These tests establish a reproducible blocker only.
