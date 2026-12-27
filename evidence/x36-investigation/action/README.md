# X36 · Deferred executable handoff

The Firefox installation gate remains open. This build changes how Windows Apps hands a selected action to the staging broker. It makes no claim that the executable ran.

## Why double-click stops

Mozilla distributes an [MSI wrapper around its full installer](https://firefox-source-docs.mozilla.org/browser/installer/windows/installer/). The [read-only MSI table inventory](actions367.json) contains no InstallFiles entry. The default condition selects RunInstallNoDir at position 1604. This is a [Binary-table executable](https://learn.microsoft.com/en-us/windows/win32/msi/custom-action-type-2) with [deferred and NoImpersonate options](https://learn.microsoft.com/en-us/windows/win32/msi/custom-action-in-script-execution-options). Engacer does not treat the latter as permission to grant host or system privileges.

* [Planner, lines 247–255 and 349](../../../user/windows8/msi-plan147.c#L247). A 3074 action enters the review path, which offers temporary staging and exits with status 50. Previously the formatted arguments were freed before the offer.
* [Kernel broker](../../../kernel/windows8/stage18.inc). This build copies the selected name, Binary key, order and expanded arguments into kernel storage before the planner releases its buffers. The temporary consistency hash covers the selected action, arguments, root, generation and package and payload digests. It is rechecked before reserving the next generation. This does not authenticate a publisher or authorize launching an action.
* [Installer transaction, line 90](../../../user/windows8/msi-install147.c#L90). The regular path requires an InstallFiles step. Reusing the existing [1026 executor](../../../user/windows8/msi-exe19.inc#L24) would also require package-specific stdout metadata. That path is for a different action profile.
* [Process creation, line 604](../../../kernel/windows8/process142.inc#L604). Native i386 admission excludes this MSI helper route. The original first image also requests writable executable sections. The standalone interpreter in [earlier tests](../runtime/README.md) is not part of Windows Apps. Its progress to LoadLibraryW cannot establish installation.

## Reproduction

Build [6046193f](https://github.com/enginsoysal/engacer-os/tree/6046193f117346fd83f69ed40dd2b1815c40c733) with python -B tools/build/m14_local.py. The independent guest uses SHA-256 12b61e1050da752d45e7e0b3297f7414a6d7a0bd32098b8b63cab83818ff601e, build 26bb6d201730f5540e1e487af7613f2f. No vendor binaries are distributed. See [guest methodology](qa/README.md).

From the source root, using Windows CPython 3.12 and LLVM:

    python -B evidence/x36-investigation/action/inspect.py PATH_TO_ORIGINAL_MSI
    python -B tests/m14/x16_headers.py
    python -B tests/m14/x17_capture.py evidence/x17/qa/fixtures.json
    python -B tests/m14/x18_stage.py
    python -B tests/m14/x35_host.py
    python -B evidence/x36-investigation/action/qa/verify.py

The broker test uses simulated user copies and disk I/O. It rejects 14 changed implementations, including skipped action and argument checks. Tests with injected read and write failures are separate from live guest observations. The offline verifier checks recorded evidence. It does not boot QEMU.

## Required before release

Implement a transaction for wrapper-only packages, a compatible child runtime bound to the installation identity, and propagation of cancellation and failure through the entire process tree. Verify the original installer, installed files, private registry state and recovery after a cold start. Removing the temporary helper does not establish rollback after a real installation.

## Independent QEMU outcome

[Review](qa/firefox/review.png) selected RunInstallNoDir at position 1604. All 251 expanded argument bytes and the terminator matched the separately read package both before and after [Stage only](qa/firefox/stage.png). All 95,785,328 staged bytes matched Binary.WrappedExe. [Removal](qa/firefox/cleanup.png) cleared the observed metadata and temporary file. The generation counter and associated directories remained. First-boot bookkeeping changed. No program was installed or run. The review exited with error 50. No error 1117 was seen in the captured logs. Five allocation failures appeared in desktop startup statistics and remain unexplained. The verifier rejected 20 altered observations.
