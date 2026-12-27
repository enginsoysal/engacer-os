# X36 · Shared UTF-16 conversion and PE32 calling conventions

**Open.** The original Firefox 160.0.1 x64 MSI cannot be installed by double-clicking in Files. There is no X36 release. The X35 download has not been replaced.

## Which build was tested?

The final development [source commit](https://github.com/enginsoysal/engacer-os/tree/6048c26bece594e7d8686350b4f6c0975f64a560) produces build fce17bf5220f2ea196c578bbc9e78daa. The exact ISO used for the final native and reader 7 trials has SHA-256 1f9bb269692de54b7127227e147e0e7aedf5c9e04d63218922f18a30f182b3e8. The build tool writes an intermediate ISO before finishing its installed kernel. Only use the final manifest after build exit. Earlier readers 5 and 6 used the X36.1 diagnostic image.

## Shared runtime

The Windows API provider now replaces unpaired UTF-16 units with U+FFFD for explicit UTF-8 output by default. With WC_ERR_INVALID_CHARS it refuses them with error 1113. Neither branch inspects application identity. See [Microsoft's conversion contract](https://learn.microsoft.com/en-us/windows/win32/api/stringapiset/nf-stringapiset-widechartomultibyte). This change does not add general Windows code page coverage.

- [Native guest and original installer protocol](native/qa/README.md). A separate PE32+ caller installed from its own MSI measured 22 cases, including size requests, buffer guards and errors. The host checks the resulting 528 bytes. Installing the test program is separate from the [original installer trial](native/qa/firefox/outcome.png).
- [22,224 host checks](codec.json) and [5,941 comparison cases](comparison.json) from 1,005 generated and fixed inputs. [Three altered copies](mutations.log) were rejected. These include the wrong replacement character, ignoring the strict flag and rejecting exact-fit buffers.
- From the clean source checkout on Windows, run python -B -X utf8 tests/m14/codepage147_host.py followed by differential.py and mutations.py in this directory from the same working directory. The differential test uses the host Windows API as an oracle. No vendor application runs on the host.

## Standalone research tools

These readers are separate programs installed by the tester. They are outside the production MSI path. The common table binds static and dynamic kernel32 requests to checked adapters. It does not expose a native address to x86 code. The loader only supports selected built-in providers. An unsupported request stops the experiment.

| Reader | What the original signed input reached | Independent observations |
|---|---|---|
| [5](v5/qa/README.md) | AreFileApisANSI | Scalar static and dynamic conversions work within a restricted profile. Default malformed UTF-16 disagreed with Windows. |
| [6](v6/qa/README.md) | FreeLibrary | Scalar trials check ANSI/OEM state and strict versus replacement behavior in the experimental reader. |
| [7](v7/qa/README.md) | LoadLibraryW | Conversion now goes to the changed native provider. Two module references supported a real query between releases. A third release and a lookup through the expired token were refused. |

The original input exited with error 50 in all three trials. It executed zero conversion calls. The successful cases for readers 5 and 6 used separately compiled scalar fixtures. Both default compiler profiles stopped with interpreter exceptions. The presence of XMM instructions and the scalar comparison suggest a decoder limitation, but do not determine the exact faulting opcode. The original failures are retained.

Each reader directory has a check.py for recorded observations. Use its build.py from the Engacer checkout with the pinned external dependency and notices described [here](../interpreter/README.md). The build uses a fresh directory. Perform a separate QEMU run for live validation. Debug exits, including deliberately nonzero test values, are documented in the individual test records.

## Remaining acceptance

The production installer plans the deferred action but does not execute it. The standalone reader does not establish installer arguments, conditions, app identity or safe handling of arbitrary programs. [The static inventory](imports.json) still shows one missing binding in the first helper and 144 of 165 missing from the native i386 table for setup.exe. These are counts of static imports, not observed calls. Reproduce with ../inventory.py and the two original files. No vendor binaries are distributed.

Installation requires a working helper and its child process under the assigned app identity. Cancellation and failure must leave no completed product. An actual cold boot must retain independently verified program files and registration. None of those gates is passed by a diagnostic process exit or a lookup.

## Original double-click result and health

Windows Apps selected RunInstallNoDir and returned 50 before launch. The helper requested simultaneous write and execute permissions. No product was created and no files were added or removed. The first-boot state file changed. No storage error 1117 was observed in the reviewed logs. The native test also recorded five failed allocations at desktop startup. Their cause has not been established. See the [independent record](native/qa/README.md).
