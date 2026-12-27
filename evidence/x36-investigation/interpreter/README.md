# X36.2 · First imported function, installation still blocked

Standalone diagnostic for trusted lab inputs only. No ISO or installer workflow change. A separate reader opens Documents/input.msi as data, selects a unique Binary stream referenced by type 3074 actions without evaluating conditions or arguments, and interprets a PE32 image in user-space buffers. It never gives that buffer native execute permission. It stops before the first Windows API and exits with ERROR_NOT_SUPPORTED. There is no x64 Firefox run, installation, registry persistence or rollback test here.

## Reproduction on a clean Windows x64 checkout

Use Python 3.12 with pefile, Git, 7-Zip, clang and lld-link. Build in a fresh directory. Obtain the signed Mozilla Firefox 160.0.1 win64 en-US MSI separately. Verify its publisher and digests against qa/vendor-check.json. Use 7-Zip to extract Binary.WrappedExe for the host comparison only.

    git clone https://github.com/wfeldt/libx86emu ../emu
    git -C ../emu checkout --detach ce81129c57fdfbf690bebc210a8db97d926cc5e7
    $p = 'evidence/x36-investigation/interpreter'
    python -B "$p/build.py" ../emu
    Get-FileHash "$p/reader.exe"
    python -B "$p/hostqa/check.py" "$p/trial.py" ../emu firefox.msi Binary.WrappedExe "$p/probe.log" 'C:/Program Files/7-Zip/7z.exe'
    python -B "$p/qa/verify.py"

The pinned external library is a build dependency. See LICENSE.libx86emu and LICENSE_INFO.libx86emu. Retain all notices in any redistribution. No linked worker, upstream library source or vendor MSI is distributed here.

## Observations

See [guest protocol](qa/README.md), [host comparison](hostqa/check.txt) and [disk observations](qa/valid/observation.json). Two runs reached KERNEL32.DLL!LoadLibraryA at 2,238,625 instructions with 4,621,367 reads and 135,256 writes. The zero-filled control exited with invalid data and produced no report. Offline checks cannot replace a live guest run. The two tools use the same instruction engine, so agreement cannot rule out a shared decoding error.

Only a subset of PE32 is mapped. The reader has a 32 MiB image bound and a 50 million instruction diagnostic budget. It does not implement Windows thread state, a general loader, a sandbox for untrusted software, or MSI execution. These are experimental limits. X35 remains the download.
