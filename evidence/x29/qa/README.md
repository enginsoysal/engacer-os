# X29 independent QEMU test of private architecture views

## Scope and method

This test uses two purpose-built Windows x64 MSI packages. Each contains one x86 executable, one x64 executable and two private DLLs of the same name under the application root. The MSI Directory table uses ordinary subdirectories System/System32 and System/SysWOW64. No host step writes private app files or registry entries. The host seeds only two installers in Downloads and a four-byte random document in Documents on a stopped copy of the clean guest disk.

The Meter package contains meter.dll and the Remote package contains remote.dll. Each DLL receives its own random salt when compiled after the ISO was built. The executables receive neither the salts nor the expected answers. Each opens C:\Windows\System32 followed by its own DLL name with CreateFileW and writes an exact copy of the opened bytes to a document. It loads the DLL via LoadLibraryW using that same path, calls Measure via GetProcAddress, releases the module and repeats with a bare filename. The export computes a 32-bit multiply by 2654435761, adds the process attach count and XORs the result with the random salt. DllMain increments the count on attach.

Both applications must be installed before the first reader runs. Each reader attempts to load the private DLL that exists only in the other application, by full path and by bare filename, and attempts to open its bytes directly. Each reader writes its own result to the same user document. Each subsequent reader consumes the previous output. Run order is Meter x64, Meter x86, cold restart, Remote x86, Remote x64, cold restart and persistence check. All three starts use only the installed disk.

The verifier records the Windows request, the private path identified by byte comparison, the SHA-256 digest and each challenge and reply. It checks both DLL hashes against the installed package files and the copy made by the guest. The process log independently supplies process ownership and the x86 mapping and unmapping events. For x64 the verifier independently compares the path and FNV-1a checksum reported by the running loader on both loads against the file opened by the guest and the installed module. This test covers private files and a shared user document. It does not claim general third-party software compatibility.

## Evidence and reproduction

Run python -B verify.py for offline review and 20 negative checks. On Windows with Python 3.12 AMD64, the matching LLVM toolchain and 7-Zip, run python -B rebuild.py to reconstruct all eight binaries from source, extract both cabinets and compare every payload byte. SHA256SUMS covers the QA directory except for itself.

For a new live run copy the Python files and probe.c to a new empty directory. From a checkout of the commit in pin.json with the M14LOCAL build under dist and the repository QEMU dependencies installed, run python -B PATH-TO/start.py. Then run verify.py and rebuild.py in the new directory. Inputs, product IDs, disk hashes and timings will differ. Preserve the fresh pin, fixture metadata, MSIs and observations together. The original guest disks and temporary local paths are excluded from this publication.
