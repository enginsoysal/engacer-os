# X36.2 · Standalone PE32 reader experiments

**Firefox installation is still blocked.** Four independently rebuilt tools were installed separately from the same X36.1 diagnostic image. The original signed MSI was data for the tools. The normal double-click installer did not run that package in these experiments. X35 remains the download.

| Reader | Last observation with vendor input | Separate checks |
|---|---|---|
| [1](qa/README.md) | Stops before LoadLibraryA | Repeat and invalid input |
| [2](modules/qa/README.md) | Engacer loads its kernel32 provider, resolves LeaveCriticalSection and releases the provider | Repeat and invalid input |
| [3](synchronization/qa/README.md) | Requests MultiByteToWideChar | Independent i386 fixture enters recursively, checks owner and depth, releases twice and exits with chosen status 142. Extra release refused with 13. |
| [4](conversion/qa/README.md) | Requests WideCharToMultiByte at 2,238,696 instructions | Same lock input again exits 142. A separate UTF-8 test checks sizing, short buffer error 122, guards and seven UTF-16 units including the surrogate pair. Its chosen exit is 30. |

In every vendor case the reader terminates with 50. The final request resolves in the native provider but has no callable adapter in reader 4. The vendor run made zero lock and conversion calls. The deliberate fixture exits are nonzero and appear as failed jobs in the raw logs. They match independently selected values after the fixture checks. No storage error 1117 was observed. The report mutation counts (81, 148, 456, 462) measure sensitivity to altered evidence, not application coverage.

Run **python -B evidence/x36-investigation/interpreter/compare.py** from the checkout to check the four sets offline. For later builds append /modules, /synchronization or /conversion to the reader directory in the build example below. Follow each linked protocol separately. The earlier reader 3 retained trailing bytes after the string terminator. All three raw reports are preserved. Reader 4 clears the field before reuse.

The adapters support one interpreted thread, a bounded table of private locks and selected conversions via Engacer's providers. They do not model general Windows thread state, concurrent lock contention, arbitrary DLLs, or interpreter isolation for untrusted input. None of the four tools is shipped in the OS. Future work requires shared, typed argument and error handling across providers, actual action execution with MSI identity and rollback, and a fresh guest installation and cold boot before release.

## Original reader 1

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
