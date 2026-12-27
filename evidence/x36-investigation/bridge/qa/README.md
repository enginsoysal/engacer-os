# X36.11 independent host observations

Tested commit 3a217b9f3b5772cd6f1b6f2289fe9a08f24289f4. Run python -B path/to/qa.py from a Windows checkout containing that commit. The harness requires Python 3, Git, clang, llvm-dlltool and lld-link. It exports the pinned source into a temporary directory, builds fresh PE32 inputs and interprets them as data. The log records the source hashes, input hashes, seeds, observed outcomes and rejected mutations.

## Confirmed correction

Run python -B path/to/fixed.py to repeat the ten cases on ce752aadc58d999f8e0c36e16c24eddc5c559585. Both commits must be present in the checkout. All ten input hashes matched. The bridge-files36.inc SHA-256 changed from d7c38a3ca306f37b7c57b61fcabfc572aaa4fa944efe9eae1311d4df82d435d5 to da3b7417623fffd10e909849fe15010836860ea22f1ccf40ff477300eed3ea99.

Mode 9 continues to report error 8. The provider now receives exactly one CloseHandle, leaving zero open RAM handles and no translation nodes. The new test enforces these counts. Removing this close in a temporary build is detected. The fixed run rejected ten compiled mutations, including the additional cleanup check. Mode 7 remains an observation of intentionally omitted guest cleanup.

## Original finding at 3a217b9f

**Mode 9 â€” newly returned handle remains open when registration fails.** At user/windows8/bridge-files36.inc lines 12â€“19 and 277â€“279 the production bridge attempts to assign a guest token to the result of CreateFileMappingA. The RAM provider returns one valid 64-bit handle. We fail the next allocation. The interpreter reports status 8 correctly, yet the provider has received zero closes and retains one open handle. No translation node remains. This was a local failure-path cleanup gap. The test stops at interpreter return and cannot establish a leak after full OS process cleanup.

Mode 7 intentionally leaves the mapping open. At interpreter return there is one open provider handle and one translation node in the global handle table. This is a lifetime observation. The harness does not run process teardown. Modes 7 and 9 record open counts without treating them as proof of successful cleanup.

## Functional checks

* Modes 1 and 3 check a shared RAM page through two distinct guest view addresses and separate virtual allocation. A value written at the last byte is visible through the read-only alias. An interior address, wrong release operation and duplicate release must fail. A closed mapping token cannot open another view. Existing views remain usable after the mapping handle closes. Mode 3 injects a failed unmap and verifies a subsequent successful retry.
* Wrong-type calls reach the simulated providers. They reject FindClose on a mapping, VirtualFree on a mapped view and UnmapViewOfFile on a virtual allocation. The result demonstrates propagation of the provider's refusal. The selected bridge code does not independently enforce those three type distinctions.
* Mode 2 checks zero-initialized local and process-heap blocks, owner separation, growth, preservation of prefix bytes, shrinking, sizes and double-free results. Mode 10 forces a failed reallocation and checks that the original bytes and capacity remain available.
* Modes 4 and 5 inject registration failures after acquiring a view or virtual allocation. Both return a null guest address and error 8 while releasing the provider object. Mode 6 stops with status 50 for an unsupported allocation option. Mode 8 stops with 6 for an invalid heap identifier.
* Sixteen direct checks in each trial exercise alignment, ownership, refusal of interior releases, last-byte bounds, separate alias permissions, shared backing, allocation failure and removal. Nine compiled temporary mutations must be rejected. A compile failure, subprocess error or timeout does not count as a rejection.

## Scope

qa.py compiles the full interpreter and the selected production functions and switch arms from bridge36.c and bridge-files36.inc. It uses real x86 instructions and guest stack arguments. Expected verdicts come from the C probes and independent Python calculations. The host supplies in-memory mapping, allocation and handle providers. These providers do not open host files or start processes on the guest's behalf. No guest program is loaded as native host code. No ISO, QEMU, disk, real Windows API backend, process teardown or application compatibility claim is covered.
