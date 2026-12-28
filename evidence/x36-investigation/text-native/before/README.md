# Native i386 and x86-64 text and FILETIME tests

The probes were compiled independently from the same C file for the two Windows architectures, installed through separate MSI packages and run on separate QEMU disks. Only KERNEL32.dll is imported. Both use the same frozen input and compute results during execution. Neither is given the expected outputs.

## What was measured

Each executable consumes 149 records from challenge.bin and emits one record per vector. These cover 93 conversions between byte strings and UTF-16, 24 string operations and 32 unsigned FILETIME comparisons. Both system code pages requested here are explicit (65001 and 1252). The vectors include a random suffix, explicit and terminated inputs, embedded NUL, length queries, exact and insufficient capacities, strict invalid sequences, permissive conversion, lone surrogates, valid pairs and CP1252 substitution. The input file contains only arguments. Each row captures the return value, last error, substitution flag or untouched sentinel and all 80 bytes of the guarded output storage. For lstrcpyW and lstrcatW the captured return is whether the returned pointer equals the original destination. String ordering uses the sign, including one non-ASCII comparison. FILETIME includes random unsigned pairs and high-bit boundaries.

Once the guest closes the report it emits the measured row count, byte length and process ID through its standard output. It remains alive briefly for observation. The harness captures the desktop, then pauses QEMU to read the stored document and log segment before process exit. The verifier checks the live and final hashes, raw bytes and matching PID with the MSI identity and installation generation. It checks recorded serial logs, worker output and notices for storage error 1117. There is one installed-disk boot per architecture. No installation ISO was generated or booted.

## References and limits

The independent model uses Python codecs, compares the chosen string pairs by code point order, and treats FILETIME as an unsigned integer. For a failed conversion its expected bytes contain the valid prefix that fits. This is a test convention. The second reference comes directly from a 64-bit Windows 10.0.26300 host using ctypes. It captures the same output layout, including all bytes on error. Exact differences inside failed conversion buffers are reported separately from different return values, error codes, substitution flags and overruns. This is a comparison with the measured host, not a guarantee of contractual behavior on other Windows versions or in other locales. The reference does not run in either guest.

The comparison file lists differing vectors, return/error/substitution triples and zero-based differing output byte positions. Nine altered observations per architecture are checked. The verifier validates the recorded differences as part of the evidence. It does not interpret mere completion as Windows compatibility.

## Reproduction

Run python -B verify.py for the recorded evidence. Use the two rebuild.py commands with text32 and text64 respectively to compare linked executable hashes. Windows Python 3.12 AMD64, LLVM and 7-Zip are used. Original executables, MSI packages and disk images are excluded. In a separate kit copy, fixtures.py CASE builds a fresh MSI for the selected architecture. New product identifiers and MSI hashes will differ. The input.py script generates a new common input and vectors. The reference.py script executes those vectors through Windows APIs on the current host. The archived results use the frozen data only.

The older ISO identifier in pin.json identifies the donor history. The native.json record identifies artifacts from the installed development kernel build. Two stopped sparse clones receive the corresponding EFI partition and CRC-paired build ID in existing installation records, runtime8.elf, msi.dll and msiexec.exe, matching MSI and common challenge. From repo root at the recorded commit, set PYTHONPATH to tools/build with the project dependencies available, run devkernel.py and then control.py KIT/CASE/inputs BASE CASE with each case and kit location substituted. BASE contains the clean donor base.json and a disk text file pointing to its local image. Output goes to ../dev36/CASE, which must be fresh. For fresh checks retain the new build and fixture metadata alongside observations.

## Initial run on f9dfa273 (08cbd08ca8981304c942058add9a766b)

- Exact agreement between ABIs was 145/149. The only four ABI differences were CP1252 conversions with insufficient capacity. Both returned zero and error 122 with identical output bytes. The i386 call left the used-default sentinel untouched each time. The x64 and Windows calls wrote zero three times and one for the substitution case.
- The independent model matched 145/149 complete rows on i386 and 149/149 on x64. The captured Windows reference matched 132/149 and 136/149 respectively.
- Beyond the four i386 flag differences, both ABIs differed from Windows in 11 failure-buffer results. Strict malformed conversions returned zero and 1113 on all three systems, but the Windows host wrote replacement bytes within the failed buffer where Engacer stopped after the valid prefix. All guard checks held.
- Two further Windows results differed. For UTF-8 output with explicit default and used-default arguments, Engacer refused with 87 and the Windows host accepted the ASCII input. The non-ASCII ordering comparison string-98 returned minus one on Engacer and plus one on this Windows host.
- The in-guest and final reports matched. Both processes exited 0 after writing observations. All 18 mutations were detected. No 1117 signature appeared in either guest log or captured worker output.
