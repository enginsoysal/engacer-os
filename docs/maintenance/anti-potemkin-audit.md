# Engacer OS anti-Potemkin audit

Project progress and audit progress are independent. The M14 roadmap records
10 of its 17 stages as complete (59%, rounded). This counts stage statuses
documented in the roadmap. The audit verifies the underlying claims separately.

## Audit coverage

An area counts as verified when its claim inventory, representative positive
and negative checks, and responses to confirmed findings are recorded.

| Area | State |
| --- | --- |
| Test validity and evidence provenance | In progress |
| Build, boot and artifact identity | In progress |
| Kernel scheduling, paging and isolation | In progress |
| Storage, installation and recovery | In progress |
| Windows loader, API behavior and original applications | In progress |
| Native desktop applications and visible state | In progress |
| Devices, acceleration and virtual hardware | In progress |
| Distribution, release and documentation claims | In progress |

### Evidence and remaining coverage

| Area | Independently observed | Coverage still required |
| --- | --- | --- |
| Test validity and evidence provenance | Optimized and deliberately failed checks for staged releases, refusal keys, resource cleanup and key desktop paths | Inventory and review other test entry points, evidence writers and success gates |
| Build, boot and artifact identity | Public M14.12 revision 3 artifact readback and separate QEMU and VMware installation and disk boot. Development ISO identity used for subsequent native tests | Rebuild and boot one exact final M14.13 candidate on the declared firmware and hardware profiles |
| Kernel scheduling, paging and isolation | Native guard outcomes and a same-build negative diagnostic test. Owned child and application teardown checks | Cover all declared scheduler, page mapping, memory pressure, and isolated process combinations |
| Storage, installation and recovery | FAT32 write-readback negative tests, installed app repair, preserved Calendar bytes and USB replacement data | Native filesystem transaction, installer, migration and power-loss cases across supported transports |
| Windows loader, API behavior and original applications | Real original 7-Zip and SQLite operations, independent Win32 comparisons, negative observations for unsupported or incomplete paths | Wider untouched application matrix, required ABI edges, shared lifecycle regressions and missing-runtime cases |
| Native desktop applications and visible state | Calculator, Calendar, System Monitor and window repaint runtime probes | Inventory remaining desktop applications and use action and persistence checks in addition to rendering |
| Devices, acceleration and virtual hardware | Native virtual USB detach, GPU work and measured release of resources in recorded development profiles | Rerun the milestone acceptance matrix on one candidate and verify original callers and physical-device claims |
| Distribution, release and documentation claims | Verified public historical payload identity and corrected stale current-release descriptions | Read back all actual release links and rendered pages for the final candidate and reconcile support claims |

Each observation applies to its recorded build, profile and command. A
development report or a passing test in isolation does not qualify the
other devices, application versions or build combinations in its row.

## Round 1 — Optimized tests and fault injection

The private-service test put the DLL removal and installer preview inside
Python assertions. Python optimization skipped both operations. Thirty
assertions in that suite were converted to unconditional checks so the
fixture operations and result gates remain active.

Initial text search flagged 35 Python test files with assertions containing
possible side effects. These are review candidates.

Verification in progress: run the installed two-AppId VirGL and private
service lifecycle suite under Python optimization. Audit coverage is still
0 of 8 areas verified end to end.

The follow-up syntax-tree inventory parsed 993 Python test files and found
11,039 remaining assertions. It flagged 118 assertions in 34 files based on
a shortlist of function names that may perform work. This narrower scan
includes multiline expressions. Each candidate still needs review. The
private-service scenario now checks the DLL is absent in the running guest
before repair and hashes the restored bytes against the original MSI payload.

The first optimized VM run reached the repair sequence and then timed out
waiting for an idle CPU while a GPU client was running. That run supplies
no passing end-to-end report. The observer now waits for consumed input
edges during active GPU work. An already-running VM still uses the
earlier observer, so its outcome will be recorded separately.

## Round 2 — M14 release gate bypass

The M14 build, VMware packaging, asset assembly and GitHub publication
entry points used 47 Python assertions for release gates. The release
readback check accepted a deliberately incorrect asset digest under
optimization. Commit de2b4d34 makes these gates unconditional.

A controlled 20-asset readback accepted the valid record in normal and
optimized mode. The former implementation accepted the altered digest in
optimized mode. The replacement rejected it in both modes. Actual
optimized invocations of the builder, VMware starter and publication
validator rejected already accepted M14.2 before creating output or
publishing. No publication was attempted.

Earlier release families still contain assertions in their publication
paths. Those paths, complete public artifact readback, and the remaining
test inventory are open. End-to-end audit coverage remains 0 of 8 areas.
M14 roadmap progress remains 10 of 17 stages marked complete (59%).

The optimized two-AppId QEMU run on build 16f2ecccf09e80a77af946d0aefc7dba
passed. It observed the missing DLL before repair and measured SHA-256
500db9eb17f3c21b729ba41dd02ecfe1823da05028c7e4ba129084cc74cc364e after
repair, matching the original payload. App B retained its own VirGL
context after app A was removed. Evidence is recorded in
[qemu-repair-optimized-audit.json](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/M14/13/development/qemu-repair-optimized-audit.json).

## Round 3 — Remaining optimized release entry points

The release directory contained 22 entry points with 155 remaining
assertions. These entry points now reject optimized execution because it
would remove their checks. All 22 rejected real optimized invocations.
The older VMware configuration helpers are still importable for the
current packager because their checked workflows are entered separately.
M14.13 development media packaged successfully with the M14 VMware
packager under optimization. Its exact build ID was
16f2ecccf09e80a77af946d0aefc7dba. Historical accepted artifacts were
outside the test writes.

Both release-tool checks and a native repair scenario now have scoped
positive and negative evidence. Full audit coverage is 0 of 8 areas.
M14 roadmap progress remains 10 of 17 stages marked complete (59%).

## Round 4 — Public M14.12 revision 3 artifact identity

Downloaded all 11 named release assets from GitHub and verified byte size
and SHA-256 against the GitHub API. The ten entries in the release checksum
file matched the downloaded bytes. The ISO matched the build manifest
and the ISO carried inside the VMware ZIP. The release tag resolved to
the manifest commit. All 876 manifest source hashes matched that commit's
Git blobs. The six public test reports matched the build ID and every
supplied ISO or starter digest matched the corresponding download.

The repository README still labelled revision 2 as current. It now links
to revision 3 and the matching evidence. The public milestone returned
a direct revision 3 release link. The static homepage response contained
release data, but its final rendered download controls were outside
this readback. The run did not independently repeat all six guest tests.

[Independent artifact readback](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/M14/12/development/public-r3-independent-identity-audit.json)

End-to-end audit coverage remains 0 of 8 areas. M14 roadmap progress
remains 10 of 17 stages marked complete (59%).

## Round 5 — Execute the public M14.12 revision 3 media

The separately downloaded ISO installed in an owned QEMU guest and
booted from disk twice. The separately downloaded VMware starter also
installed and booted from disk twice. VMware additionally installed the
original MSI and opened, moved and closed the original 7-Zip file manager.
The audit observed the exact published build ID on disk-only startup.

The QEMU observer previously copied the ISO digest from a manifest
without measuring the file used for the run. The VMware observer
measured the starter but omitted a check against the starter manifest.
Commit efdc457b adds both comparisons and keeps the selected observer
gates unconditional. Under optimization the newer observers refused
altered ISO and ZIP bytes before starting a VM. The hardened QEMU
observer also completed the positive run under optimization.

- [QEMU boot report](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/M14/12/development/qemu-public-r3-independent-boot.json)
- [VMware boot and original 7-Zip report](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/M14/12/development/vmware-public-r3-independent-boot.json)

These tests qualify the specified public artifact and virtual profiles.
Physical boot and other build editions remain open. End-to-end audit
coverage remains 0 of 8 areas. M14 roadmap progress remains 59%.

## Round 6 — MoveWindow repaint semantics

The Win32 MoveWindow implementation ignored bRepaint. A move requested
with repaint enabled could return before any client WM_PAINT callback.
The updated client path uses UpdateWindow for an immediate callback and
honors the no-repaint request in the automatic client invalidation path.
The native probe counts callbacks with repaint disabled and enabled
before exercising the existing WGL resize and presentation checks.

The original and corrected builds are under test. The scope is client
repaint timing. Parent-region repaint and other Win32 window messages
require separate qualification. The Win32 contract is documented in
[Microsoft's MoveWindow reference](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-movewindow).

## Round 7 — Installer fault-injection entry points

Three more native scenario entry points used assertions to perform setup
mutations. The AppX scenario stages package bytes and drops framework
files, the lifecycle scenario deletes product and generation records,
and the repair scenario deletes a sidecar and the executable. Optimized
Python would skip these writes and remove result checks.

Commit 25b60b03 makes these entry points refuse optimization before
starting a scenario. Each refused a real optimized invocation. Each
still accepted its help invocation in standard mode. A full rerun of
these legacy scenarios is outstanding. The guest installer was outside
the scope of this correction.

The prior MoveWindow candidate was rejected by the native probe at
exit code 107 after the no-repaint move caused a pending paint. The
corrected candidate is still being built and qualified.

Audit coverage remains 0 of 8 areas end to end. M14 roadmap progress
remains 10 of 17 stages marked complete (59%).

The corrected MoveWindow candidate passed the same optimized QEMU probe.
It verified the no-repaint and immediate repaint observations, two live
resizes, 12 swaps, 87,162 matching visible pixels and zero retained pages.
The negative run and successful result are recorded below.

- [Old build rejection](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/M14/13/development/qemu-move-window-repaint-before.log)
- [Corrected build](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/M14/13/development/qemu-move-window-repaint.json)

## Round 8 — Calculator used a stale value after invalid input

Entering 1 + 2.1234567 and pressing equals originally cleared the error
and calculated from the last valid six-place value. An invalid edit now
stays invalid until the user clears it or corrects the entry. The
existing six-place arithmetic and truncation rules still apply.

The former production calculation failed the expanded host test.
The repaired implementation passed 17 established cases and 512 seeded
comparisons against Python Decimal. Four invalid operation cases
preserved the error and two corrected entries recovered exact results.
The host test ran with Python optimization and uses unconditional gates.
[Host evidence](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/calculator-host-error-recovery.json)

The installed QEMU test for the published and corrected builds is
running. It drives Calculator by normal guest input and checks the
native application state consumed by the display. This round does not
mark the desktop audit area complete. M14 roadmap progress remains 59%.

The negative QEMU run on public M14.12 revision 3 reproduced the bug:
the native app reported an error for 2.1234567, then displayed 3.123456
and dropped the error after equals. That run correctly failed the new
test. The fixed candidate is still building.

The corrected development ISO installed in QEMU and passed two disk-only
starts. On the installed guest, the same probe observed `2.1234567` with
the error set both before and after equals. Backspace followed by equals
produced `3.123456` and cleared the error. This verifies the Calculator
repair on native QEMU. The broader desktop audit remains open.
[Native evidence](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/calculator-native-error-recovery.json)

The next desktop check covers failed Calendar note loads. Calendar launches
a new window from the tray, so the tray date selection does not replace an
open window's draft. The note-loading path still needs a negative test for
an unreadable or malformed note after switching from a valid note.

## Round 9 — Calendar note load failure

**High severity, partial implementation.** On the Calculator development
build `1c501029be84716e8122999f63c627e7`, Calendar loaded a valid note
and then silently reused its text when opening a different day's file with
invalid UTF-8. Editing and saving changed the destination on disk from
`696e76616c6964205554462d383a20ff` to `previous day onlynew`.
The original path was `/Users/Owner/AppData/Calendar/2026-12-04.txt`.
The stopped-disk readback independently confirmed the overwritten bytes.

In `kernel/desktop/apps74.inc:62` at `0e32176a`, the broker accepted
the bytes and assigned the destination CRC. The worker's
`user/desktop7.c:61` skipped invalid UTF-8 without resetting its editor.
The existing save guard therefore treated the stale worker text as the
correct destination content.

The repair validates text before loading and resets the worker to an empty
editor on any read failure. The original source is left unclaimed, so the
existing save guard rejects replacing it. The negative reproduction and
positive retest use `py -3.10 tests/m14/calendar_invalid_note_native.py
--revision stage13calc` and the same command with `stage13calendar`,
respectively, from installed QEMU baselines of those revisions. The
positive development build and retest are in progress. Coverage remains
0 of 8 areas signed off, and M14 roadmap progress remains 10 of 17 (59%).

## Round 10 — Precision of the native isolation diagnostic

**Medium severity, partial implementation.** On commit `a53bfd3e`,
the System Monitor diagnostic at `kernel/desktop/session.c:1201`
accepted any nonzero request result for each probe. The unmodified
installed QEMU candidate produced the real expected exceptions and
timeout, as shown in the recorded serial trace.
[Unmodified baseline](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/isolation-diagnostic-before.json)

The fix records the CPU exit reason in `kernel/desktop/app.c` and
requires the expected exception vector, timeout, or validated completion
with rejected reply data for its corresponding probe. The test drives
System Monitor through its normal UI. A differential test substitutes a
different contained CPU fault in the disposable Calculator fixture to
expose whether the old and repaired diagnostics distinguish it.

The standalone Calendar build failed its build-input integrity check
after a subsequent source change. A second attempt exceeded the
packager's revision name limit. The combined `stage13iso` candidate
uses a supported name and contains both fixes. Its installed QEMU tests
are pending. Coverage remains 0 of 8 areas signed off, and M14 roadmap
progress remains 10 of 17 (59%).

The negative test on the old installed build confirmed the false positive.
The guest actually reported vector 13 in place of vector 6 for the first
probe, then System Monitor still reported success. The test stopped with
exit 1. Reproduce with `py -3.10 tests/m14/isolation_diagnostic_native.py
--revision stage13calc --mutate-probe`.
[Negative QEMU evidence](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/isolation-diagnostic-mutated-before.json)

## Round 11 — Disk-format write verification

**Genuine implementation in tested host scope.** The FAT32 formatter
writes and reads back real sectors through the production disk adapter,
as implemented in `kernel/install/disk71.c:16`. A successful control
wrote the expected signatures. Five separate 64 MiB formatting runs
then acknowledged but discarded one write each. Both boot sectors,
both FSInfo sectors and the first FAT reserved entries independently
caused the operation to return `D71_IO`. The test checked the bytes
directly on the in-memory disk.

Reproduce with `py -3.10 tests/m71/write_readback_audit.py`. A
temporary Windows host DLL built from the same C with the readback
comparison outcome ignored returned success after losing the primary
boot-sector write. The audit correctly failed on that mutant. The
production source was untouched. The test covers visibility through
the block interface, while power-loss and native adapter cases are
still part of the wider storage audit.

[Disk-format audit evidence](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/disk-format-write-readback.json)

Coverage remains 0 of 8 areas signed off, and M14 roadmap progress
remains 10 of 17 (59%).

### QEMU follow-up for rounds 9 and 10

Development build `bd84eda5e39eeeecd100452ff7661d47` completed
an installation and two disk-only boots under QEMU. The Calendar retest
confirmed an empty editor and a read-error notice after the malformed
load. Editing and attempting to save preserved the original bytes, as
verified by direct readback from the stopped test disk.
[Verified Calendar repair](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/calendar-invalid-note-after.json)

System Monitor passed with the expected event sequence in the unmodified
guest. On a separate disposable fixture the same substituted processor
exception previously accepted was contained and rejected as the wrong
result. This verifies the diagnostic repair on this build.
[Corrected normal trace](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/isolation-diagnostic-after.json)
[Corrected negative trace](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/isolation-diagnostic-mutated-after.json)

[Installed candidate and disk-only boots](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13iso-qemu-install.json)

## Round 12 — Activation-context compatibility reference

The class-6 success without writing data in
`user/windows8/actctx-api1411.inc:83` was flagged during source review.
A Windows DLL query launched from the Python process requested a 168-byte
result. An independent, manifest-free Windows executable using the same
class instead returned success and zero bytes for buffers of 0, 1, 64
and 256 bytes. The first experiment used a different process context and
cannot serve as a reference for the manifest-free case. The provisional
unsupported-response edit was reverted after this comparison.

The same standalone executable is now used for the Windows/QEMU
comparison. It records result, last error, returned size, and bytes
changed, with class 2 as a positive control. Verification covers the
empty-context case. Manifest parsing and side-by-side assembly resolution
remain outside that case, as described in the M14.11 milestone.
[Microsoft query contract](https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-queryactctxw)

The matched native run agreed with Windows on all five queries. The
class-2 control returned and changed all 64 bytes. All four class-6
queries succeeded with zero returned bytes, an unchanged output buffer,
and the same preserved last-error value. This is genuine behavior for
the tested empty-context case. The launch used the checked console
slot in a disposable test install. Its runtime log names `7z.exe`,
but the file in that slot was the owned audit fixture, whose SHA-256
is in the report. This evidence does not qualify the original 7-Zip
application.
[Matched Windows and native QEMU evidence](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/activation-context-reference.json)

## Round 13 — System message results

The Unicode formatter at `user/windows8/api.c:1513` on commit
`9850f475` had a fallback that returned a positive character count
and a generic message for unknown IDs. The ANSI formatter already
returned the missing-message error for IDs outside its English table.
The implementation now shares the bounded table and buffer handling,
and corrects separate English messages for IDs previously grouped
together. The Windows reference independently returned error 317 for
128 seeded unknown message IDs in the initial Unicode probe.

The matched executable compares 15 known codes and 128 seeded unknown
IDs for each API. Use `py -3.10 tests/m14/actctx_query_native.py --probe
format-message --revision stage13iso` for the older installed build
and use `stage13fmt` for the new build. The native tests are in
progress. Assembly binding, broader Windows application compatibility
and storage coverage remain open. Audit coverage is still 0 of 8
areas complete. The M14 roadmap records 10 of 17 stages (59%).
[Microsoft formatter contract](https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-formatmessagew)

The negative QEMU run used the same executable as the Windows reference.
Both Windows entry points rejected 128 out of 128 sampled unknown IDs.
The old Engacer ANSI entry point did the same. Its Unicode entry point
accepted all 128 and wrote the same generic sentence. The test rejected
the old image. The ANSI control also found six specific English message
mismatches. An independent host comparison checked all 23 replacement
table entries against Windows with no mismatches. The rebuilt native
candidate still needs its same-executable retest.
[Negative Windows and QEMU differential evidence](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/format-message-native-before.json)

## Round 14 — M14.13 development evidence identities

Independent inventory of the 99 development JSON files identified
62 development build IDs. Fifty reports matched an available local
manifest and the actual SHA-256 of its ISO. Forty-three carried a
build ID and ISO hash without a local matching manifest. Six had no
complete ISO identity pair, including two source-level driver
inventories. Those categories measure local provenance availability.
A matching hash establishes artifact identity. Claim-level validation
still needs the exact test, scope and captured observations.

Run `py -3.10 tests/m14/development_evidence_inventory.py` from the
project root. The report lists each input SHA, per-report result, and
the separately read ISO digests. The set covers many different images.
M14.13 final acceptance still needs one release candidate and the
original-caller, ownership, teardown and resource checks required by
the milestone across the declared device profiles.

Audit coverage remains 0 of 8 areas signed off. M14 roadmap progress
remains 10 of 17 (59%).
[Development evidence inventory](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/m1413-local-evidence-inventory.json)

All 64 relative local links in the M14.13 milestone resolve to tracked
files in this checkout.

## Round 15 — Native USB detach and random byte readback

The older USB test used removable Python assertions for the baseline,
in-flight deadline, DMA counts, and imported bytes. The strengthened
test verifies the ISO hash and booted build explicitly. It generates
3072 random bytes outside the guest and compares them with the data
read from the stopped VM's filesystem after hot replacement.

The installed QEMU BOT run passed under Python optimization. It
observed the in-flight transfer, reclaimed exactly seven DMA pages,
read the new device's data byte for byte, and preserved the backing
image SHA-256. Reproduce with `py -3.10 -O
tests/m14/usb_transfer_detach1413_native.py --image-revision
stage13iso`. The UAS run with `--uas` is in progress. This round
covers the declared virtual xHCI storage path. Physical devices,
other controllers and full M14.13 acceptance remain open.

[Native BOT audit evidence](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/usb-bot-random-readback.json)

Audit coverage remains 0 of 8 areas signed off, and M14 roadmap
progress remains 10 of 17 (59%).

### QEMU follow-up for rounds 13 and 15

Build `96ae636596364a2499e3026584b275af` installed and completed
two startups from disk. On that build, the identical owned Win64
fixture matched Windows on 15 known codes for each of the ANSI
and Unicode entry points. Both rejected every one of their 128
unknown-ID requests with error 317 and left the caller buffers
intact. The bounded English system-message repair is verified.
Other languages and message resources outside this profile remain
outside the tested implementation.
[Corrected native formatter evidence](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/format-message-native-after.json)

The initial UAS fixture attempted to reuse a QEMU block node still
held by the throttled disk. That run stopped with a QMP permission
conflict before replacement. The revised fixture uses two physically
separate test backing files with independent random content. Both
UAS and BOT passed under Python optimization, with eight and seven
DMA pages reclaimed, respectively. Both backing-file hashes matched
their initial values, and all 3072 bytes imported into the guest came
from the replacement. Neither test establishes physical hardware
acceptance.
[UAS evidence](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/usb-uas-independent-replacement.json)
[BOT evidence](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/usb-bot-independent-replacement.json)

## Round 16 — Current release claims and original SQLite startup

Three active M14 overview pages disagreed with the current release
status. They still named M14.4 or M14.8 as the current media, or said
all eight later stages were unstarted. Their introductions now point
to the status and individual evidence pages. Historical claims remain
available under their dated scope. The audit makes no new release
completion claim.

A new original-application probe pins the vendor SHA3-256 of the
SQLite 3.54.1 Windows AMD64 archive and the SHA-256 of its unchanged
`sqldiff.exe`. The regular installed-product executable picker is
used. No app-specific loader exception is added. A source comparison
identified eight of its KERNEL32 imports in the documented fatal
refusal table. Resolving those import slots establishes neither API
behavior nor a complete SQLite task. The first QEMU launch mapped the
binary and exited with code 1. Its console did not contain the Windows
missing-arguments diagnostic. The test originally interpreted the
loader's `bytes` field as file length. The implementation prints
the PE mapped image size. The corrected probe checks both the exact
file readback and the mapped-image fingerprint and is being repeated.
[SQLite vendor archive](https://sqlite.org/download.html)

Audit coverage remains 0 of 8 areas signed off, and M14 roadmap
progress remains 10 of 17 (59%).

The corrected probe confirmed the original executable bytes on the native
volume and observed the matching PE mapped size (3506176) and FNV source
fingerprint (46296804). It reached the native PE entry path. The Windows
and Engacer exit values were both 1, but only Windows emitted the
missing-arguments diagnostic. This is **partial implementation**.
The no-argument probe did not qualify actual database comparison.

A separate Windows control compared two independently seeded SQLite
databases. Its 23-line SQL output, replayed against the first database
using the host Python SQLite engine, reconstructed the second
database's rows. This establishes the reference for a native positive
test. Native comparison and stderr fidelity remain open.
[Original x64 startup](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/original-sqldiff-amd64-startup.json)
[Windows database comparison reference](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/original-sqldiff-windows-random-reference.json)

## Round 17 — Refusal-key verification and SQLite data comparison

**Misleading test success.** Before the repair, `py -3.10 -O
tools/build/m14_targets145.py --check` printed PASS while the
ordinary check rejected stale generated provider data. The old
host test also mishandled `msi.dll` imports, which use provider
ID 0. The generator now verifies the frozen import report against
its source inventory and the current provider IDs, and regenerates
only the refusal-key include. Runtime provider additions and the
559 existing diagnostic keys are preserved.

The compiled C host test completed 1502 checks under optimization.
Two temporary input mutations altered a refusal key and a provider
name, respectively. Both failed under optimization, without a PASS
marker. This verifies diagnostic data, not API behavior.
[Optimized and negative check evidence](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/target-refusal-generation.json)

The original SQLite database comparison reached the protected child
process and returned exit code 0. The ordinary guest console showed
none of the 23 SQL statements produced by the same vendor executable
on Windows, and independent replay could not pass. This remains
partial implementation. The next controlled comparison redirects the
original child's output through the implemented inherited pipe so
the test can distinguish console handling from missing SQL output.
[Original SQLite console comparison](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/original-sqldiff-native-compare-before.json)

Audit coverage remains 0 of 8 areas signed off, and M14 roadmap
progress remains 10 of 17 (59%).

The initial attempted pipe redirection ran the unchanged vendor image
and received an ordinary end-of-stream with no SQL bytes. Both the child and launcher
exited with code 0. The independent output oracle correctly failed the
test and recorded the discrepancy. Redirecting the output alone does
not resolve the compatibility gap. The next check isolates file reads
and standard-stream writes around the original process.
[Original SQLite inherited-pipe comparison](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/original-sqldiff-native-pipe.json)

### SQLite I/O control

On the same installed image, an owned child received both quoted
database paths through the same CreateProcess route. It read both
complete files through Win32 CreateFileW and ReadFile. Their independently
calculated FNV results matched the host: `22c9b678` and `fb59a94c`.
The child wrote one result through stdout and the other through stderr.
Both appeared in the job output. This confirms the input bytes and
direct Win32 output. A later trace found that the fixture had placed
the inherited-stream flag at the wrong offset, so this control did
not prove pipe transport.
The original sqldiff executable still produced no SQL, so the gap
remains open in the original executable's runtime path. Reproduce the
control with `py -3.10 tests/m14/original_sqldiff_audit.py --compare
--capture-pipe --io-control`. The control is an owned fixture. The
original vendor comparison remains separately recorded.

[Native I/O control result](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/original-sqldiff-native-io-control.json)

Audit coverage remains 0 of 8 areas signed off, and M14 roadmap
progress remains 10 of 17 (59%).

### Original SQLite binary changeset

The original vendor tool's `--changeset` option compares databases
and writes a persistent binary changeset. The first attempt targeted
the installed program directory, where normal apps lack write
authority. It exited with code 1 and left no readable changeset.
Moving the requested output to the ordinary user Documents folder
required no compatibility-layer change.

On the exact `stage13fmt` candidate, the unchanged original
`sqldiff.exe` produced an 849-byte file identical to the one
generated by the same binary on Windows. The SHA-256 digest was
`6fac36866cb011b4b89bdfa2e0e52526ce8f829128787a902f21c552863fa580`.
The native observation came from the stopped VM's filesystem.
Reproduce with `py -3.10 tests/m14/original_sqldiff_audit.py
--compare --changeset --capture-pipe`. This is genuine native
database comparison in the tested file-output mode. The console SQL
mode and missing-argument diagnostic still need correction.

[Native changeset result](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/original-sqldiff-native-changeset.json)
[Protected output-path attempt](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/original-sqldiff-native-changeset-protected-path.json)
[Vendor implementation and options](https://raw.githubusercontent.com/sqlite/sqlite/version-3.54.1/tool/sqldiff.c)

Audit coverage remains 0 of 8 areas signed off, and M14 roadmap
progress remains 10 of 17 (59%).

### SQLite pipe correction and console repair

Diagnostic observation showed that the child received default output
handles even in the requested pipe mode. The test had put
`STARTF_USESTDHANDLES` at byte 56 instead of 60. The fixture now
uses the actual Win64 layout and asserts its field offsets.
On the unchanged development ISO, the correctly redirected
original binary produced all 23 SQL statements. The result matched
Windows and independently replaying the statements reconstructed
the expected 64 rows. This corrects the earlier pipe conclusion.

The diagnostic runtime also observed successful database reads
followed by a console-path CreateFileW refusal with error 50.
Microsoft's UCRT opens `CONOUT$` for console output. The compatibility
runtime now opens a process-local output handle that uses the
existing console writer and supports independent closure. The
plain-console native comparison and stale-handle control are
pending on the repaired ISO.

[Verified inherited-pipe result](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/original-sqldiff-native-pipe-verified.json)
[CreateFileW console-device contract](https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-createfilew#consoles)

Audit coverage remains 0 of 8 areas signed off, and M14 roadmap
progress remains 10 of 17 (59%).

The console trace report is intentionally identified as an
instrumented-runtime diagnostic. The standard-image positive and
negative results remain separate. The trace's runtime SHA-256
identifies the substituted observer build.
[Console diagnostic trace](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/original-sqldiff-console-diagnostic.json)

The direct console control failed on the previous standard runtime.
Its first `CreateFileW("CONOUT$", GENERIC_WRITE, ..., OPEN_EXISTING)`
operation returned error 50. It never reached the writes or original
application. This isolates the console-device refusal from SQLite's
database operations.
[Old standard-runtime console control](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/console-output-handle-before.json)

## Round 18 — IPP host validation under optimization

**Misleading test success.** In `tests/m14/ipp1413_host.py`, removable
assertions checked the independent request bytes and performed several
parser calls, including truncated responses and short output buffers.
An altered expected end-of-attributes byte made the ordinary old test
fail. The same deliberately incorrect expectation printed all three
PASS lines under Python optimization.

The test now evaluates IPP requests, responses, transfer results and
ownership checks in both modes. Normal and optimized runs passed with
the correct expectation and refused the same mutation before a PASS
marker. Reproduce the positive check using `py -3.10 -O
tests/m14/ipp1413_host.py`. The transport host fixture uses controlled
I/O. The independent native two-AppId loopback IPPS replay on the
recorded development ISO is a separate check.

[Host mutation evidence](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/ipp-host-optimized-checks.json)

Audit coverage remains 0 of 8 areas signed off, and M14 roadmap
progress remains 10 of 17 (59%).

### Repaired console output on the exact native image

QEMU installed build `71b73c66cad5cf7dfe7e5be8cd9584be` and
completed two disk-only starts. The same console-handle probe that
failed on the old image opened two distinct handles. Each produced
a visible write. Closing the first rejected a subsequent write
through that handle and left the second handle and stdout usable.

The unchanged original `sqldiff.exe` then compared the same two
databases via the ordinary console, without redirection. All 23
SQL statements matched Windows after line-ending normalization.
Applying that SQL independently reproduced the target rows.
The no-argument diagnostic remains a separate regression test.

[Console and original binary retest](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/console-output-handle-after.json)
[Exact native installation and disk boots](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13con-qemu-install.json)

The separate no-argument regression on build
`71b73c66cad5cf7dfe7e5be8cd9584be` also passed. The original process
returned exit code 1 and emitted the same missing-database diagnostic
as Windows. Both the positive SQL output and the negative console
message are now verified for the pinned original binary. This closes
the tested console finding. It qualifies neither every Windows
console API nor the wider application matrix.
[Native error-path regression](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/original-sqldiff-console-error-after.json)

### IPPS end-to-end replay

A fresh owned guest replayed the two-AppId IPPS loopback test on
the verified historical development ISO with build ID
`517cfaa0a053f57709f6c456a2e98ef8`. The endpoint received eight
PDF jobs and the expected twelve query and cancellation requests
over TLS 1.2. The second app continued printing after removal
of the first and after an ISO-free restart. The two measured
four-page increases were attributable to the Windows transition
stack. The subsequent same-boot print operations retained zero
additional pages.

The existing capture retained only the last boot. Independent
Ethernet/IP/TCP readback found 32 outbound and 16 inbound printer
payload frames in that capture. The parser counted no payload for
the wrong port and refused a truncated copy. The strengthened
test retains separate captures for both boots, sends fresh PDF
content for each app, and requires the actual received-byte
hashes and both traffic directions. Its optimized native replay
is in progress. This is a controlled virtual printer test with
owned probes under the two installed AppIds, with physical
printer output still unverified.

[Native two-owner IPPS replay](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/ipps-two-owners-baseline-replay.json)

The native print test previously left the previous `results.json`
success in place when a new invocation failed before reaching its
report writer. The entry point now records an unpassed running
state before any setup and replaces it with a failed state on
exception. An isolated optimized host check preloaded an old
success, then injected an endpoint-startup error. The current report
was unpassed both during setup and after failure. The original
historical evidence remains separate from the per-run report.
[Stale success regression](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/ipps-stale-report-rejection.json)

A separate integrity readback grouped the audit's ISO-bound reports
by build and independently hashed all five corresponding local ISO
files. Every recorded build-and-digest pair matched its local
manifest and ISO bytes. This check also includes negative results;
an artifact identity link does not change a failed test's outcome.
[Audit artifact readback](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/local-audit-iso-readback.json)

The optimized native replay passed on the same verified historical
ISO. App A and B received separately randomized 627-byte PDFs.
All eight documents received over TLS 1.2 matched the independently
generated hashes. The 12 query and cancellation requests matched
their expected job IDs. App B printed after removing A and after
a disk-only reboot. The two QEMU Ethernet captures independently
contained printer TCP payload in both directions. The initial boot
showed 96 outbound and 50 inbound payload frames, and the post-reboot
boot showed 32 outbound and 15 inbound frames.

Reproduce with `py -3.10 -O tests/m14/print1413_native.py --submit
--job-control --two-apps --image-revision stage13devipps`. Both
PDF hashes and both capture digests are recorded. The result
qualifies the declared loopback TLS profile, with physical
printing and integrated candidate acceptance still open.

[Randomized two-owner native print evidence](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/ipps-two-owners-random-optimized.json)

## Round 19 — Native IPPS rejects an untrusted certificate

**Genuine implementation in the declared loopback scope.** The QEMU
guest connected to the expected printer hostname. The endpoint
presented a freshly generated, self-signed certificate for that same
hostname. The native application reached EndDocPrinter and exited
with its expected rejection code 102. The endpoint accepted zero
jobs, and the spool and transfer state were empty after process exit.

Independent packet readback extracted the 752-byte DER leaf certificate
from the actual TLS handshake. Its SHA-256 matched the generated
untrusted certificate in the run record. Repeating on the same
verified development image with the trusted endpoint delivered eight
randomized PDF jobs, including App B after removing App A and an
ISO-free restart. Both app ownership and positive recovery checks
remained active under Python optimization.

Reproduce with `py -3.10 -O tests/m14/print1413_native.py --submit
--job-control --two-apps --image-revision stage13devipps
--untrusted-first`. This round observes the historical development
trust profile. A physical printer and the overall release acceptance
remain open.

[Native negative and trusted recovery evidence](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/ipps-untrusted-certificate-native.json)

Audit coverage remains 0 of 8 areas signed off, and M14 roadmap
progress remains 10 of 17 (59%).


## Round 20 — host-storage recovery and MSI journal

The M6 volume runner and MSI journal runner embedded production calls
inside Python assertions. Optimization removed 32 checks in the volume
runner and 47 in the MSI runner, including calls that created fixtures
and executed the operations under test. The original optimized volume
runner failed at the corruption stage after silently skipping its
earlier checks. Classify this as defective test evidence, high severity,
since those earlier checks could be reported as passed without running.
The MSI runner also left prior success JSON in place after a failed rerun.

Both runners now evaluate the checks under optimization. The MSI runner
clears stale reports before starting. The volume runner requires every
acknowledged replacement to return the complete new byte sequence after
remount. A failed write may recover either complete checksummed version.
Reproduce with `py -3.10 -O tests/m6/volume.py` and
`py -3.10 -O tests/m14/journal147_host.py`.

The production C volume code passed 188 attempted injection positions,
of which 182 reached a write or flush callback. A temporary mutation
supplied the old bytes for the replacement while retaining the
independent new-byte expectation. The optimized runner failed at
readback. The journal ran 543 checks against production C; changing the
foreign-file patch outcome expected by the oracle to success caused it
to fail and remove a seeded stale success report.

[Volume run](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/volume6-host-optimized.json) ·
[MSI journal run](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/msi-journal-optimized.json)

These tests qualify host execution with adapter faults. Guest power-loss
recovery and physical storage qualification remain open. Audit coverage
remains 0 of 8 areas signed off, and the M14 roadmap remains at 10 of 17
(59%).


## Round 21 — frozen M6 evidence provenance

The Round 20 storage rerun wrote into the M6 release evidence directory
and replaced a report already pinned by M6 acceptance. This was an
evidence integrity regression with high severity. The new report's
SHA-256 started with `9f58bde3`, while the existing acceptance records
`c521c8a8`. The two reports also identify different native C and header
inputs.

Restored the original release report by exact hash and independently
checked all 106 evidence hashes in the [M6 acceptance record](../../evidence/M6/acceptance-results.json).
All matched. The volume runner now writes fresh reports under
`build/m6/volume`. A new optimized run passed, and the separately archived
[audit result](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/volume6-host-optimized.json) matches the
current runner's SHA-256. Reproduce with `py -3.10 -O tests/m6/volume.py`.

This checks the archived evidence bytes and current host behavior.
Requalifying the historical media or current guest storage remains a
separate test. Audit coverage remains 0 of 8 areas signed off, and the
M14 roadmap remains at 10 of 17 (59%).


Across 18 active acceptance records containing an `evidence_sha256`
map, all 2,716 references matched. The superseded [M7 Night profile
record](../../evidence/M7/history/night-profile-line-endings/README.md)
sits in a history directory without the 176 attachments it references.
Its companion README records the source byte mismatch that required
a new Night build. The current M7 acceptance record has 176 matching
references. Digest agreement establishes byte identity only.


## Round 22 — native resume from a seeded registry migration

The migration runner used Python assertions for the fixture build check,
fixture preparation and post-boot byte comparisons. Optimization
removed those operations and checks. It also left a prior success report
after a failed preflight. This is a high-severity test evidence defect.
The checks now execute under optimization, stale results are cleared at
startup, and the shared owned-image clone checks remain active.

Run `py -3.10 -O tests/m14/migration1410_native.py --stage 12` with the
existing matching private A/B fixture. On two installed QEMU boots from
an owned disk, the migration preserved all nine legacy records, copied
seven exact payloads to private storage, skipped one modified value and
one competing ownership claim, removed the seeded staging tree, and
wrote the expected journal receipt. An optimized run supplied with an
incorrect fixture build ID failed before cloning and removed the prior
success report. An optimized clone invocation also refused an external
source path.

The recovery precondition was seeded on a stopped disk. This proves
native handling of that state. Exact interruption during a live
migration, interrupted EXE migration and physical storage remain
unverified by this run.

[Native readback report](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/migration1412-optimized-native.json)

Audit coverage remains 0 of 8 areas signed off, and the M14 roadmap
remains 10 of 17 (59%).


## Round 23 — atomic rename and publication fault tests

The M8 rename runner reported success with zero interruptions under
`python -O`. Its Python assertions contained storage calls, including the
operation used to count I/O boundaries. The native migration publication
checker also exited 0 with `NDEBUG`, which removed its C assertions and
their storage calls. Both were high-severity false-green configurations.

The hardened rename runner passes 146 injected faults under `python -O`;
the C checker passes 146 migration and 146 maintenance interruptions
under `NDEBUG`, including write refusals and partial writes. Every
injection in the C checker must reach its intended I/O callback.
Each remount checks a complete old or new view and the unchanged legacy
file. Temporary copies of production `volume6.c` were changed to return
success before doing any work in `v6_rename` and `v6_move_tree11`,
respectively. Both hardened tests rejected the resulting binaries.

Reproduce with `py -3.10 -O tests/m8/rename.py`. For publication, compile
`tests/m14/migration_publication1410_host.c` and
`kernel/storage/volume6.c` together with Clang flags
`-O2 -DNDEBUG -DENGINE_M7 -DENGINE_M8 -DENGINE_M11 -DENGINE_M14 -Iinclude`,
then execute the result.

[Run counts, mutations and hashes](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/storage-publication-optimized.json)

These storage-callback tests leave live guest and physical power-loss
recovery open. Audit coverage remains 0 of 8 areas signed off, and the M14
roadmap remains 10 of 17 (59%).


## Round 24 — original SQLite binary on unseen database inputs

The earlier pipe comparison used a fixed fixture. The runner now accepts
a recorded seed to vary row contents and selected row IDs, with explicit
empty strings, apostrophes, punctuation, surrounding spaces and a long
value. The development ISO, original vendor archive and executable are still
checked by digest. The runner clears its previous result before vendor
preflight. A temporary wrong vendor digest failed preflight and removed a
seeded success report before starting QEMU.

With seed `1962276700`, original x64 `sqldiff.exe` ran as a child on the
installed development image and produced 23 statements over its
inherited pipe. Normalized SQL matched the Windows reference. Independent
replay yielded all 64 expected rows including exact string contents.
Removing the insert for row 67 from the observed output caused a
readback mismatch despite the original successful exit.

Reproduce with `py -3.10 -O tests/m14/original_sqldiff_audit.py
--revision stage13con --compare --capture-pipe --seed 1962276700`.

[Native output and replay evidence](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/original-sqldiff-randomized-native.json)

This is genuine execution of one vendor tool on the recorded development
image. The wider original-application matrix remains open. Audit coverage
remains 0 of 8 areas signed off, and the M14 roadmap remains 10 of 17 (59%).


## Round 25 — original SQLite command-line shell

The vendor archive also contains a distinct x64 `sqlite3.exe`. The
observer extracts the original image, verifies its bytes on the test
volume, and starts it under the installed development kernel using a
thin launcher with an inherited output pipe. The existing sqldiff
launcher compiles to the same SHA-256 as in Round 24.

The shell executed a read-only ordered query on a newly seeded database.
All 64 rows matched both native Windows and Python's independent read
of the fixture, including exact value bytes. The stopped guest disk
contained the identical input database after execution. Changing one
returned value while keeping the row count fixed failed the output
comparison.

Reproduce with `py -3.10 -O tests/m14/original_sqldiff_audit.py
--revision stage13con --compare --capture-pipe --sqlite-shell --seed
1836757260`. [Native shell and readback
evidence](../../evidence/audit/original-sqlite-shell-native.json)

Classify the observed query as genuine. The test did not exercise
database writes, interactive shell editing or arbitrary Windows
applications. Audit coverage remains 0 of 8 areas signed off, and the M14
roadmap remains 10 of 17 (59%).


## Round 26 — original SQLite transaction and persistent readback

The unmodified x64 SQLite shell ran in the installed QEMU guest against
a randomized database in Documents. It rolled back a deletion, then
committed a text update and an insert. All 65 queried rows matched Windows
and the independently computed result. The stopped guest image was
read again with GPT, volume metadata and payload CRC checks active.
The on-disk database passed SQLite integrity checking, matched all rows
in the Windows-written database and retained the rolled-back row.
The unchanged input database failed the persisted row comparison despite
being structurally valid.

Reproduce with `py -3.10 -O tests/m14/original_sqldiff_audit.py
--revision stage13con --compare --capture-pipe --sqlite-shell
--sqlite-write --seed 1091730739`.
[Native transaction and readback](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/original-sqlite-write-native.json)

This establishes genuine commit and rollback for one application on the
recorded development build. Abrupt interruption during commit,
concurrent writers, WAL mode and broader application compatibility
remain open. Audit coverage remains 0 of 8 areas signed off, and the M14
roadmap remains 10 of 17 (59%).


## Round 27 — independent disk reader integrity under optimization

The shared offline reader in `tests/m7/session.py` put GPT header and
entry-array CRC validation, the payload CRC, and its maximum read size
inside Python assertions. A read of the actual stopped Round 26 QEMU
image returned corrupted bytes under optimization when its last
SQLite payload byte was flipped at the reader boundary. Classify this
as a high-severity validation gap in the audit harness. Round 26 also
included a separate normal-mode raw read of the same database.

The integrity and size checks now run under `python -O`. The real,
unchanged stopped image still produces the exact audited SHA-256. A
read-only wrapper separately flipped one byte in the primary GPT
header CRC (byte 16 of LBA 1), one byte at the start of the GPT entry
array, the signature byte of both Engine metadata banks, and the final
payload byte. All four altered reads were refused. Passing a maximum
size one byte below the real SQLite file length was also refused.
The wrapper opened the source image in read mode and injected each
mutation into returned bytes.

To reproduce, use the owned Round 26 image, read
`/Users/Owner/Documents/audit-write.db` through `session.document`
under `py -3.10 -O`, and repeat with the mutations above applied to
separate read streams. The two bank headers are 71 4 KiB blocks apart
starting at the fifth GPT partition. [Readback and corruption
evidence](../../evidence/audit/offline-volume-corruption-optimized.json)

This verifies the evidence reader's rejection paths. Guest crash
recovery and physical storage qualification remain open. Audit coverage
remains 0 of 8 areas signed off, and the M14 roadmap remains 10 of 17 (59%).


## Round 28 — Files import and installed restart

The earlier USB replacement scenario checked the imported payload on
the stopped disk once. It did not establish that the destination was
absent before the import or that the file remained intact after boot.
Those checks now run under Python optimization using the offline GPT,
volume and file CRC verifier from Round 27.

The native Files UI imported 3,072 independently generated bytes from
a replacement BOT device with the same filename as the disconnected
device. The saved file matched the replacement bytes, differed from
the former device's payload, and survived a separate installed boot
without the ISO. Both USB images remained byte-identical and the
disconnect released all seven DMA pages assigned to the first device.
Classify this specific import and persistence path as genuine.

Reproduce with `py -3.10 -O tests/m14/usb_transfer_detach1413_native.py
--image-revision stage13iso`. [Native Files and restart evidence](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/files-usb-import-restart-native.json)

Physical USB and broader Files workflows remain open. Audit coverage
remains 0 of 8 areas signed off, and the M14 roadmap remains 10 of 17 (59%).


## Round 29 — Windows thread progress without cooperative waits

The historical thread fixture called Sleep and wait APIs throughout its
workers. This showed functional waits but left progress during
non-yielding user code unproven. Its host observer also used removable
Python assertions to check outcomes. The observer now checks those
outcomes under optimization and clears old success before preflight.
A temporary wrong ISO digest was refused and a seeded prior success
report was removed.

The new synthetic probe runs two threads that alternate 32 transfers
of a shared turn during one process. Assembly inspection confirmed
that the exchange performs loads, comparisons, branches and stores
without calls or software traps. The installed QEMU guest completed
the exchange in both launches, while the serial trace recorded distinct
native process starts and exits with status zero. The measured repeat
retained zero managed pages. The fixture is synthetic and uses the
existing disposable test app slot.

Reproduce with `py -3.10 -O tests/m14/thread_native2.py
--image-revision stage13con --preemption --cycles 1`.
[Native thread and assembly evidence](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/windows-thread-preemption-native.json)

This establishes native noncooperative thread progress on the recorded
development build. Scheduler fairness across priorities, multiprocess
pressure and the remaining kernel coverage stay open. Audit coverage
remains 0 of 8 areas signed off, and the M14 roadmap remains 10 of 17 (59%).


## Round 30 — Windows thread priority changes actual execution order

The earlier priority fixture checked API set/get and thread completion.
The new variant creates two suspended threads in the same order,
assigns priorities +2 and -2, and releases both workers from a shared
manual-reset event. An atomic index records the order of the first
operation by each worker. The second case reverses the priority
assignment while preserving creation and resume order.

Two launches on the installed QEMU development image succeeded. The
first priority assignment yielded worker order 0,1 and the reversed
assignment yielded 1,0. A deliberately fixed ordering fed to the
optimized host oracle failed even with the previous round's CPU-only
handoff success marker present. This demonstrates a real scheduling
effect under these two ready-thread conditions.

Reproduce with `py -3.10 -O tests/m14/thread_native2.py
--image-revision stage13con --preemption --cycles 1`.
[Native thread priority report](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/windows-thread-priority-native.json)

This does not qualify every priority band, starvation behavior, or
scheduling across competing processes. Audit coverage remains 0 of 8
areas signed off, and the M14 roadmap remains 10 of 17 (59%).


## Round 31 — Windows audio publishes the supplied PCM waveform

The previous HDA observer could accept any loud stereo signal with a
2:1 channel ratio. Its playback call and validation gates were Python
assertions, so optimization could remove the call and the checks. The
observer now executes the operation and checks under optimization,
verifies the source ISO, and clears stale results before starting.

The synthetic x64 caller sent a WAV with 120 seeded polarity symbols
repeated five times. The recorded QEMU ICH9 HDA output began with all
28,800 stereo PCM frames byte for byte. The optimized oracle rejected
an unrelated 2:1 waveform and the inverted sequence. The guest
reported a released audio owner and zero active DMA bytes after the
process exited. On a separate installed development build started
without an HDA controller, both attempts returned device error 1117
and retained zero DMA bytes.

Reproduce with `py -3.10 -O tests/m14/audio1413_native.py
--image-revision stage13con --seed 1487319245` and
`py -3.10 -O tests/m14/audio1413_native.py --image-revision stage13status
--without-controller`. [Audio output and no-controller
evidence](../../evidence/audit/hda-seeded-waveform-native.json)

This verifies QEMU playback of the supplied signal and an explicit
failure profile. Physical audio, controller-reset recovery and the
final M14.13 release matrix stay open. Audit coverage remains 0 of 8
areas signed off, and the M14 roadmap remains 10 of 17 (59%).


## Round 32 — VMware SVGA exact visible pixels

The desktop drag observer converted RGB differences to luminance before
counting matching pixels. Changing the red value of every pixel by one
in an actual framebuffer crop still scored 100% under that comparison.
The corrected RGB comparator rejected all altered pixels. This was an
oracle defect, separate from the observed guest rendering.

The first optimized VMware rerun timed out reading the framebuffer
because optimization skipped an authentication-status read embedded in
an assertion. The shared loopback framebuffer observers now execute the
handshake reads, bounds checks and coverage checks under optimization.
The SVGA runner also applies its own checks under optimization and
removes a prior result before testing.

The new VMware UEFI run verified the starter archive and embedded ISO.
Both the native desktop drag and bundled 7-Zip window drag produced
two device-confirmed FIFO fences and 100% matching RGB pixels in the
translated captures. The independent re-read reproduced exact RGB.
The subsequent framebuffer fallback used the explicit simulated
timeout, and Calculator opened afterward.

Reproduce with `py -3.10 -O tests/m14/svga1413_vmware.py
--image-revision stage13signal --windows`.
[VMware RGB and fence evidence](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/vmware-svga-exact-rgb-native.json)

Physical GPU qualification and spontaneous timeout recovery stay open.
Audit coverage remains 0 of 8 areas signed off, and the M14 roadmap
remains 10 of 17 (59%).


## Round 33 — same committed development media in QEMU and VMware

Built `stage13audit` from the exact inputs of commit
`86b0978f2395d3ddcf68569c97ac93da50e52d81`. The current checkout was
used after confirming the bytes of all 891 build sources against Git.
The VMware starter contained the exact same ISO bytes. The separately
generated VM disks were blank before installation.

QEMU and VMware each installed the image and booted it twice with
the ISO detached. Independent log readback verified the build ID in
all six installation and startup logs and the installed-volume marker
on all four detached boots. VMware retained the host's original VM
inventory and used its UEFI starter with Secure Boot off.

Build via `tools/build/m6.py` using revision `stage13audit` and profile
`distros/engacer-desktop-m14-stage13.json`. Package the starter via
`py -3.10 -O tools/release/vmware_starter14.py --stage 13
--image-revision stage13audit`. Run `tests/m14/native1.py --stage 13
--image-revision stage13audit --profile compact` and
`tests/m14/vmware4.py --stage 13 --image-revision stage13audit --boot-only`.
[Same-media install and disk boot evidence](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13audit-exact-qemu-vmware-boot.json)

Full feature acceptance on this exact build, Secure Boot and physical
hardware still need separate runs. Audit coverage remains 0 of 8 areas
signed off, and the M14 roadmap remains 10 of 17 (59%).


## Round 34 — USB and HDA on the same M14.13 development ISO

The four QEMU profiles below all used the exact `stage13audit` ISO from
Round 33. The USB runner now also checks the ISO digest against the
build manifest. The audio observer accepts this revision for both
controller-present and controller-absent runs.

| Profile | Observed outcome |
| --- | --- |
| USB BOT | Detached during active I/O, reclaimed seven DMA pages, and imported a distinct 3,072-byte replacement file. |
| USB UAS | Detached during active I/O, reclaimed eight DMA pages, and imported a different 3,072-byte replacement file. |
| ICH9 HDA present | All 28,800 input stereo PCM frames matched the recorded output byte for byte. Audio DMA returned to zero. |
| HDA absent | Both playback attempts returned error 1117 and retained zero DMA bytes. |

After a separate disk-only boot in each USB profile, independent disk
readback confirmed the exact replacement bytes and the installed build
identity. Both source devices and both replacements retained their
original backing hashes.

Run `py -3.10 -O tests/m14/usb_transfer_detach1413_native.py
--image-revision stage13audit` with and without `--uas`. Run
`py -3.10 -O tests/m14/audio1413_native.py --image-revision stage13audit`
with `--seed 1096745261` for playback and `--without-controller` for
the failure case. [Same-ISO USB and HDA evidence](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13audit-exact-usb-hda.json)

The audio caller is synthetic. Original multimedia callers, the rest
of the device matrix and physical hardware remain open. Audit coverage
remains 0 of 8 areas signed off, and the M14 roadmap remains 10 of 17 (59%).


## Round 35 — keyboard and mouse on the same M14.13 development ISO

The raw-input observer now checks its results under Python optimization,
clears stale results before starting, and hashes the ISO before cloning
the installed boot fixture. The synthetic Win64 probe checks the
supplied displacement and allows independent runs with different
signed X and Y values.

In QEMU, the USB mouse reconnected with a new handle, the stale handle
was refused, and the keyboard continued delivering packets and key
chords. The reconnected mouse delivered (-9,14), both middle-button
transitions and a +120 wheel delta. The separate AppId run used (11,-7).
It exercised the private probe inside each separately installed app
environment. The Notepad++ AppId still received input after removing
the 7-Zip installation and after an installed disk-only reboot.
All four paired phases retained zero app pages. Independent stopped
disk readback confirmed the missing first ownership record and the
surviving second ownership record and exact private probe binary.

Use `py -3.10 -O tests/m14/keyboard1413_native.py --image-revision
stage13audit --isolation` with `--hotplug --motion -9 14` and with
`--pair --motion 11 -7`. [Same-ISO raw input and ownership
evidence](../../evidence/audit/stage13audit-exact-raw-input.json)

The app environments were installed from their packages, and the raw
input caller was synthetic. Original app input behavior across the
physical-device matrix remains open. Audit coverage remains 0 of 8
areas signed off, and the M14 roadmap remains 10 of 17 (59%).


## Round 36 — SVGA and file controls on the same M14.13 development ISO

The shared `stage13audit` ISO from Round 33 passed the VMware SVGA
test. Two device-confirmed copies moved the native desktop window,
and two moved the bundled 7-Zip File Manager. Exact RGB crops from the
independent framebuffer captures matched after translation. The
framebuffer fallback and Calculator recovery followed an explicitly
simulated timeout.

On the same ISO in QEMU, the synthetic Win64 file-control probe wrote
a 5,327-byte file and queried a 40-byte range starting at byte 5,302.
The observed result was a 25-byte range ending at EOF. The probe also
verified write-only, short-buffer, overflow and closed-handle refusals,
uncompressed-format query output, and overlapped success and error
completion reporting. The independent raw-disk reader found the
complete file bytes, and the run retained zero managed pages.

Reproduce with `py -3.10 -O tests/m14/svga1413_vmware.py
--image-revision stage13audit --windows` and
`py -3.10 -O tests/m14/file_control1413_native.py
--image-revision stage13audit --file-size 5327`.
[Same-ISO SVGA and file controls](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13audit-exact-svga-file-control.json)

The file-control evidence covers tested operations on regular files.
Physical GPU, general device IOCTL support and the full release matrix
remain open. Audit coverage remains 0 of 8 areas signed off, and the
M14 roadmap remains 10 of 17 (59%).


## Round 37 — exact HDA arbitration and AppId lifecycle on the shared ISO

The two-AppId HDA observer previously recognized channel ratios.
It now additionally requires the exact input PCM, rejects the other
app's complete signal where it should be absent, and checks that
contention playback contains the owner's signal before the second
app's signal. A constant signal satisfying the old channel-ratio
rule failed the strengthened oracle under Python optimization.
The observer checks the ISO hash and clears stale results before boot.

On the exact `stage13audit` ISO from Round 33, both AppIds played their
own complete 28,800-frame signals. The Notepad++ AppId played the
same exact signal again after removing the 7-Zip AppId and after
a disk-only reboot. Stopped-disk readback confirmed the first app's
ownership record was gone while the second retained its ownership,
test executable and private WAV.

In a separate QEMU run on that same ISO, a foreign stop attempt
preserved the active stream, and the second AppId received busy
error 170. The recording contained at least 12,000 exact frames from
the active owner followed by all 28,800 exact frames from the
second AppId after the owner stopped.

Run `py -3.10 -O tests/m14/private_services1412_native.py
--image-revision stage13audit --audio` with and without
`--audio-contention`. [Same-ISO HDA arbitration and lifecycle
evidence](../../evidence/audit/stage13audit-exact-hda-two-owners.json)

These tests use synthetic Windows audio callers in real installed app
environments. Original multimedia callers, physical audio and controller
reset stay open. Audit coverage remains 0 of 8 areas signed off, and the
M14 roadmap remains 10 of 17 (59%).


## Round 38 — WGL and two private GPU clients on the shared ISO

On the exact `stage13audit` ISO from Round 33, a synthetic Windows x64
app used WGL and OpenGL imports to write and read pixels on VirGL.
The independent framebuffer capture contained an exact solid rectangle
of 87,162 expected RGB pixels. The run covered two target resizes,
scissor clipping and rejection, stale-context rejection and zero
retained managed pages after process exit.

In the separate two-AppId run, the private probes checked two distinct
non-primary BGRA colors. The kernel reported simultaneous contexts
with different owners and handles. The Notepad++ AppId retained the
same owner/handle pair across 7-Zip removal, checked its rendered
pixels before stopping, and reported success again after boot.
Explicit stop removed the remaining GPU context. Independent
stopped-disk readback confirmed the first ownership record was gone
and the second app still had its exact private probe.

The first observer timed out after stopping the simultaneous GPU
services because pointer settling required a CPU idle indication.
The retry checked whether the input queues had consumed the pointer
events throughout the GPU scenario. The UI click path still waited
for the expected repaint.

Reproduce with `py -3.10 -O tests/m14/file_control1413_native.py
--image-revision stage13audit --gpu --wgl` and
`py -3.10 -O tests/m14/private_services1412_native.py
--image-revision stage13audit --gpu`.
[Same-ISO WGL and GPU ownership evidence](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13audit-exact-wgl-gpu-owners.json)

These tests qualify the reported virtual rendering paths. Original
OpenGL callers, wider compute and physical GPUs remain open. Audit
coverage remains 0 of 8 areas signed off, and the M14 roadmap remains
10 of 17 (59%).


## Round 39 — private software driver and nested guest on the shared ISO

On the exact `stage13audit` ISO from Round 33, the synthetic user-mode
WDM fixture returned 635 for buffered input 317 and 230 for deferred
input 193. The previous historical values were 20 and 5, respectively.
The caller also verified cancellation, removal drain, output buffer
preservation, and recovery after an unresolved import. The stopped
disk contained the exact supported and unsupported driver images.
The installed original 7-Zip executable matched the pinned upstream
payload and produced a ZIP whose bytes extracted to the same input
both in the guest and through the independent ZIP reader.

On the same ISO under QEMU nested AMD SVM, the WHP test changed the
nested AMD64 program's addend to 0x37 and observed RAX
`0x11223344556677bf` after halt. Disk readback located the altered
instructions in the installed probe. The probe checked mapped and
unmapped guest addresses, port I/O exits and emulated input, cancellation,
and teardown with zero retained managed pages. The separate QEMU
profile with SVM disabled refused setup.

Use `py -3.10 -O tests/m14/file_control1413_native.py
--image-revision stage13audit` with `--driver --console-fix` and with
`--whp --whp-long`. [Same-ISO WDM, original 7-Zip and nested-guest
evidence](../../evidence/audit/stage13audit-exact-wdm-whp.json)

This verifies the app-private software-driver path and the tested
virtualization profile. Privileged hardware drivers, broader Windows
hypervisor APIs and physical virtualization qualification remain open.
Audit coverage remains 0 of 8 areas signed off, and the M14 roadmap
remains 10 of 17 (59%).


## Round 40 — local Winspool bytes and original SQLite on the shared ISO

On the exact `stage13audit` ISO from Round 33, the Winspool probe
staged 8,193 independently generated bytes. The QEMU observer read
three active kernel spool pages and verified the requested length
and exact bytes against the probe's fixture. A separate read matched
that input against its bytes in the compiled PE. Abort and close
cleared spool slots and transfer state, and the task retained zero
pages. The same test refused a cleartext IPP printer URI and rejected
an invalid document. This test staged locally without submitting.

The original vendor `sqlite3.exe` also ran on this exact ISO.
With a different recorded dataset it rolled back a deletion and
committed a text update and insert. The 65 output rows matched the
Windows comparison, and independent stopped-disk readback confirmed
the installed vendor bytes, the database integrity and the persisted
row map. The original multimedia and print-client matrices remain
to be verified separately.

Reproduce with `py -3.10 -O tests/m14/print1413_native.py
--image-revision stage13audit` and
`py -3.10 -O tests/m14/original_sqldiff_audit.py --revision stage13audit
--compare --capture-pipe --sqlite-shell --sqlite-write --seed 1987064429`.
[Same-ISO spool and SQLite evidence](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13audit-exact-spool-sqlite.json)

End-to-end IPPS remains independently qualified only on the separately
configured development trust profile. Physical printing and broad
application compatibility remain open. Audit coverage remains 0 of 8
areas signed off, and the M14 roadmap remains 10 of 17 (59%).


## Round 41 — Secure Boot on the exact M14.13 development media

Two disposable VMware UEFI VMs used the same ISO and blank starter
disk. With Secure Boot disabled, the M14.13 kernel entered and the
installer appeared. With it enabled, VMware firmware logged
`SECUREBOOT: Unsigned.` and `SECUREBOOT: Image DENIED.` before the
loader or kernel ran. The framebuffer fell through to EFI network
boot. The host VM inventory was unchanged.

Independent inspection extracted the x64 EFI program from the ISO's
El Torito FAT image and from the USB IMG's GPT EFI partition. Both
contained identical EFI program bytes. The PE certificate table
address and size were both zero. This confirms the development
artifacts are unsigned and fail this Secure Boot policy.

To reproduce, extract two disposable copies of the Round 33 VMware
starter and set `uefi.secureBoot.enabled` to `FALSE` and `TRUE`
respectively in their VMX files. Use the same verified ISO bytes and
new blank disks. Compare the firmware `vmware.log` and guest serial
output. [Firmware and EFI inspection](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13audit-secure-boot-refusal.json) ·
[Firmware screen](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13audit-secure-boot-refused.png)

The historical owner-enrolled M4.5 Secure Boot qualification applies
to its own signed artifacts. The current VMware result does not
diagnose the Dell Precision 7520 black screen with Secure Boot off.
Physical boot and a signed M14.13 release remain open. Audit coverage
remains 0 of 8 areas signed off, and the M14 roadmap remains 10 of 17 (59%).


## Round 42 — raw USB IMG and legacy BIOS on the same candidate

QEMU UEFI opened the exact M14.13 raw IMG from an xHCI USB mass-storage
device. The firmware serial log identified the USB boot path before
loader entry. No optical medium was attached. Installation and the
desktop restart succeeded. Two subsequent independent starts used
the installed disk with neither USB installer nor ISO attached.
The original IMG remained byte-identical.

The same candidate's ISO independently installed and booted in
QEMU with SeaBIOS. Serial output recorded the BIOS kernel handoff
on the installer and both later disk-only starts. Independent
readback checked installer success, actual build identity and the
installed-volume marker in both profiles.

Reproduce with `py -3.10 -O tests/m14/native1.py --stage 13
--image-revision stage13audit --profile compact --media usb` and
the same invocation with `--firmware bios` in place of
`--media usb`. [Raw IMG, BIOS and disk-only
evidence](../../evidence/audit/stage13audit-exact-usb-bios-boot.json)

Virtual USB and BIOS qualification leaves the Dell Precision 7520's
firmware, USB stick and display behavior open. Audit coverage remains
0 of 8 areas signed off, and the M14 roadmap remains 10 of 17 (59%).


## Round 43 — clean checkout build failure and repair

A detached checkout of the Round 33 source commit failed on Windows
after provisioning dependencies. Its ordinary `build/m14-native`
directory selected the minimal raster profile instead of M14's
validated font atlas. The original workspace silently relied on
a junction whose resolved directory name was `m14`. This was a
high-severity clean-build defect. Correcting raster selection made
compilation proceed to a second failure at link time. Installer
bundle generation used the same directory-name assumption and
omitted app catalog and notice symbols.

Both generators now take the logical build profile. M13 and M14
raster output from arbitrarily named directories matched the
reviewed raster-lock hashes. The corresponding bundle source matched
the output generated using the old directory names as well.

At commit `5d9b82c9`, a clean detached checkout with a regular build
directory produced the `stage13repro` ISO. Independently verified all
891 build inputs against Git and all 13 produced artifacts against
their recorded size and digest. The new image installed in QEMU and
booted from the installed disk twice with media detached.

On Windows use a short checkout path or Git's `core.longpaths=true`
to materialize deep historical evidence paths. Use the existing
pinned build toolchain and Python dependencies. Build `stage13repro`
with `tools/build/m6.py` and `distros/engacer-desktop-m14-stage13.json`,
then run `py -3.10 -O tests/m14/native1.py --stage 13
--image-revision stage13repro --profile compact`.
[Clean build and native boot evidence](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13repro-clean-build-and-boot.json)

The fixed build is a new revision. Full feature and hardware
acceptance, and byte-identical repeat builds of that revision, remain
open. Audit coverage remains 0 of 8 areas signed off, and the M14
roadmap remains 10 of 17 (59%).

### Round 44 - repeat packaging from identical clean-build inputs

The production dual-firmware packager generated identical USB images but
two different ISOs from identical kernel, init and EFI FAT inputs.
Both ISO boot images matched exactly. All 24 byte differences occurred
in the ISO volume descriptor and directory-record timestamps. The
pinned PyCdlib dependency also supplies the modification date while
serializing the volume descriptor. This is a medium-severity
reproducibility defect. The remediation must control timestamps at
write time and verify repeated hashes and boot behavior.
[Repeat packaging evidence](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13repro-media-repeat.json)

This check covers packaging only. Audit coverage remains 0 of 8 areas
signed off. The M14 roadmap remains 10 of 17 (59%).

### Round 45 - stable timestamps in the boot ISO packager

Both ISO entry points now use a fixed UTC volume and directory date.
The writer also replaces the primary descriptor modification field
that PyCdlib generates during serialization. Repeating the round 44
test gave identical hashes for both ISOs and both USB images. The
parsed BIOS and UEFI boot members matched the pre-fix payload hashes.
Boot verification of the corrected ISO and a second independent full
build remain open. Audit coverage remains 0 of 8 areas signed off, and
the M14 roadmap remains 10 of 17 (59%).
[Corrected packaging evidence](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13repro-media-repeat-fixed.json)

### Round 46 - live boot of the corrected ISO

The exact round 45 ISO reached kernel entry under QEMU OVMF and
SeaBIOS. Both runs reported preemption and balanced page accounting.
The test booted the live CD without a disk and stopped shortly after
kernel entry. Installer and full feature acceptance for this ISO
remain open, as does a two-build clean reproducibility test.
[QEMU serial evidence and reproduction instructions](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13repro-media-fixed-qemu.json)

Audit coverage remains 0 of 8 areas signed off, and the M14 roadmap
remains 10 of 17 (59%).

### Round 47 - clean-checkout installation with the corrected packager

The independent detached checkout of 07f340c6 built the stage13stable
candidate using the stage 13 distro manifest. The compact QEMU test
installed that exact ISO and booted the resulting disk twice with
installer media removed. Reproduce with the round 43 commands and
replace stage13repro with stage13stable in the build and test commands.
A repeat build and full feature and physical acceptance remain open.
[Build hashes and QEMU results](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13stable-clean-build-and-boot.json)

Audit coverage remains 0 of 8 areas signed off, and the M14 roadmap
remains 10 of 17 (59%).

### Round 48 - second clean build and VMware installation

Two separate detached checkouts of 07f340c6 using the same pinned
environment built byte-identical stage13stable ISO and USB images.
The VMware starter bundled the same ISO. VMware installed onto a
blank disk, then booted the installed disk twice with the ISO
disconnected. Secure Boot was off and the test was run in boot-only
mode. Physical and full application acceptance remain open.
[Image comparison and VMware results](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13stable-repeat-build-and-vmware.json)

Audit coverage remains 0 of 8 areas signed off, and the M14 roadmap
remains 10 of 17 (59%).

### Round 49 - Windows application task in VMware

Stage 13 previously forced the boot-only harness path. Removing that
CLI restriction while still requiring an isolated revision allowed
the existing original MSI and file-manager window test to run against
the exact round 48 starter. Guest input installed the bundled MSI and
launched, moved and closed the application window. This checks one
known bundled application and its window lifecycle. Previously unseen
applications and broader GUI behavior remain open.
[VMware original MSI evidence](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13stable-vmware-original-msi.json)

Audit coverage remains 0 of 8 areas signed off, and the M14 roadmap
remains 10 of 17 (59%).

### Round 50 - unseen x64 bzip2recover import failure

Classify this as partial implementation of Windows runtime compatibility
(medium severity). The unmodified Git for Windows bzip2recover 1.0.8
binary produced its usage message and exit code 1 on Windows with no
arguments. The exact stage13stable guest mapped the verified bytes, but
the PE import resolver rejected 24 msvcrt.dll imports before the app
could print that message. The job correctly failed. Comparing only the
exit code would have produced a false pass.

Reproduce by using the existing no-argument executable picker journey
in tests/m14/original_sqldiff_audit.py with the stage13stable baseline.
For this audit the harness was adapted in memory to allow that revision,
source the original binary from Git for Windows mingw64/bin, and compare
the Windows 'usage is' output. The guest and vendor binary were
unmodified. See user/windows8/loader141.inc:306 and :317 for the genuine
unsupported-import path and user/windows8/providers145.inc:2 for the
provider table. Implement and independently test the missing CRT
semantics through the shared provider, then run a functional bzip2recover
case with a generated input. This round covers startup only.
[Native and Windows observations](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13stable-original-bzip2recover.json)

Audit coverage remains 0 of 8 areas signed off, and the M14 roadmap
remains 10 of 17 (59%).

### Round 51 - shared CRT export review and first repairs

The provider now exposes calloc through the existing overflow-checked,
zero-initializing allocator, strncmp through bounded unsigned-byte
comparison, and __iob_func through the existing three-entry standard
stream table. These are shared msvcrt exports. A host test compiled the
exact strncmp body with the Microsoft ABI and passed six cases covering
zero length, boundary equality, signedness and NUL termination. Guest
verification of the new exports remains open.

The same review found a Potemkin implementation in
user/windows8/api.c:224 (medium severity). The registered fgetc function
ignores its stream and always returns EOF. The related fflush validates
only the standard array and performs no flush. The shared CRT still
needs real descriptor-backed stream I/O, error handling, formatting and
guest verification before the round 50 binary can be treated as
supported. The prior unsupported-import result remains authoritative.

Audit coverage remains 0 of 8 areas signed off, and the M14 roadmap
remains 10 of 17 (59%).

### Round 52 - standard CRT streams use the existing handle I/O

The shared standard-stream adapter now reads stdin through ReadFile
and writes stdout and stderr through WriteFile. It distinguishes EOF
from read errors internally, preserves byte values including NUL and
0xff, and reports write failures. These streams are unbuffered, so
fflush has no CRT buffer to drain. This change covers standard streams
only. The existing Win32 console input path still returns no bytes;
the change makes redirected standard input usable through the
existing pipe and file paths. Guest runtime verification is pending.

Audit coverage remains 0 of 8 areas signed off, and the M14 roadmap
remains 10 of 17 (59%).

The detached checkout of 6ad2024b built stage13crt, installed its ISO
in QEMU, and booted twice from disk with installer media removed. The
round 50 application probe still failed. The new exports disappeared
from the import errors and further unsupported exports reached the
24-error reporting cap. A controlled host test passed seven checks of
the exact stream adapter. Actual redirected CRT I/O in the guest
remains unverified.
[Build, boot and application retest](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13crt-build-boot-and-retest.json)

### Round 53 - original SQLite regression after CRT changes

The unmodified vendor SQLite shell on stage13crt returned all 65
expected rows for seed 3279841627. Its output matched the same vendor
binary on Windows and independently derived rows. Stopped-disk
readback passed database integrity checking, preserved the committed
changes, and retained the row from the rollback. The harness used the
round 40 command with stage13crt and the new seed, allowing the new
revision in memory. This verifies the known SQLite transaction and
process-output journey on the new candidate. It does not exercise the
new msvcrt fgetc adapter directly.
[SQLite regression report](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13crt-original-sqlite-regression.json)

Audit coverage remains 0 of 8 areas signed off, and the M14 roadmap
remains 10 of 17 (59%).

### Round 54 - native CRT redirected stdin

The stage13crt QEMU guest read five bytes (00 ff 80 11 5d) through
msvcrt!fgetc and observed EOF twice after closing the pipe writer.
The x64 PE is tests/m14/crtpipe_audit.c. Compile freestanding with
Clang for x86_64-pc-windows-msvc; link at base 0x14000000 with
entry:entry, subsystem:console, no default libraries and import
libraries for the declared functions. Run via the same disposable
picker flow as round 50. Require the exact success marker and exit 0.
The read function pointer also supplies a PE relocation.

On Windows the same executable exited 20 at the first read. This
exposes a compatibility difference in using SetStdHandle after CRT
initialization. Test inherited redirection with a separately launched
child to compare equivalent startup conditions. The guest result
establishes direct adapter behavior only. Interactive console input,
full stdio semantics and the original bzip2recover case remain open.
[Native CRT pipe result](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13crt-native-pipe.json)

Audit coverage remains 0 of 8 areas signed off, and the M14 roadmap
remains 10 of 17 (59%).

### Round 55 - inherited CRT stdin with a negative control

The stage13crt QEMU guest and Windows both accepted the five-byte input
and reported two EOF reads when the pipe was present at process
startup. For reproduction, remove pipe creation and SetStdHandle from
crtpipe_audit.c so the child reads inherited stdin. Use the existing
launcher capture flow, CreatePipe on a second pipe, write the fixed
payload, close its writer and pass the reader as startup.input.
On Windows feed the exact child program the same bytes via subprocess
stdin. Require the exact output marker and exit 0 from both. Changing
the first expected byte in the child from 00 to 01 while leaving the
pipe data untouched resulted in exit 20 and no success marker in both.

The post-start SetStdHandle difference from round 54 remains open.
[Positive and negative observations](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13crt-native-inherited-pipe.json)
Audit coverage remains 0 of 8 areas signed off, and the M14 roadmap
remains 10 of 17 (59%).

### Round 56 - separate CRT and Win32 standard handles

The CRT records its descriptors at startup. Later Win32 SetStdHandle
calls leave those descriptors in place. A clean stage13crt2 build
installed and booted in QEMU twice after ISO removal. Repeating the
round 54 and 55 probes against that exact ISO and Windows produced
matching results for both scenarios. Changing the Win32 handle after
startup did not redirect the established CRT stream (exit 20), whereas
the inherited pipe case read all five bytes and got EOF twice (exit 0).
Broader descriptor and CRT APIs, interactive console input, and the
original bzip2recover case remain open.
[QEMU and Windows results](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13crt2-standard-handle-parity.json)

Audit coverage remains 0 of 8 areas signed off, and the M14 roadmap
remains 10 of 17 (59%).

### Round 57 - audio regression on the current CRT candidate

The exact stage13crt2 ISO still performed PCM playback through
QEMU HDA. The host capture contained 28,800 valid stereo frames.
It matched a new seeded pattern and rejected the inverted pattern.
Removing the controller produced device error 1117 on two attempts.
Both runs reported zero retained DMA bytes after process exit.
Reproduce with tests/m14/audio1413_native.py --image-revision
stage13crt2 --seed 918273645, then repeat with --without-controller.
For this audit the revision was added to the harness allowlist in
memory. This is a virtual HDA test using the development x64 caller.
Original media app and physical audio acceptance remain open.
[Audio results](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13crt2-hda.json)

Audit coverage remains 0 of 8 areas signed off, and the M14 roadmap
remains 10 of 17 (59%).

### Round 58 - active USB transfer teardown on the current candidate

The exact stage13crt2 QEMU guest handled disconnection during active
USB storage transfers for BOT and UAS. Seven and eight DMA pages,
respectively, were reclaimed. The replacement device supplied a new
3,072-byte random payload that persisted across a disk-only restart.
The source backings were unchanged. This establishes virtual
transport teardown and resumed storage access. Physical controllers,
and native execution of original Windows USB drivers, remain open.
[USB test results](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13crt2-usb-transfer-detach.json)

Audit coverage remains 0 of 8 areas signed off, and the M14 roadmap
remains 10 of 17 (59%).

### Round 59 - spool observation and generation guard mutation

QEMU on stage13crt2 staged 8,193 independently observed bytes,
rejected cleartext queues and non-PDF input, and released all observed
spool pages, slots and transfer state after abort and close. Run
print1413_native.py --image-revision stage13crt2 with that revision
substituted for stage13audit in the harness. No job was submitted.

The host device-generation test passed against the actual dispatcher
excerpt. Removing its print-generation guard in memory made the
stale generation assertion fail in the compiled test executable.
The test mocks the generation store and device backends, so an actual
reinstallation with a live old device client remains open. See
kernel/windows8/process.c:1483 for the guard.
[Native spool and host mutation results](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13crt2-spool-and-generation-mutation.json)

Audit coverage remains 0 of 8 areas signed off, and the M14 roadmap
remains 10 of 17 (59%).

### Round 60 - independent private registry and generation readback

The generation lifecycle observer initially failed on the Notepad++
StartMenuShortcut value. Stopped-disk inspection found that the private
registry uses flat k<key>.<value> record names alongside the legacy
v-prefixed layout. The observer filtered out the flat records. The
private observer now recognizes both forms and still checks record
integrity, identity and content against the immutable MSI journal.
It also refuses optimized Python because assertions are required.

The corrected observer passed the original Notepad++ MSI installation,
removal, reinstallation and final removal on stage13crt2. Independent
disk readback confirmed generations 1, 1, 2, 2, and the final cold boot
retained the personal document. Reproduce with generation1410_native.py
--private-registry without -O, substituting stage13crt2 for stage10
(and STAGE13CRT2 for STAGE10) in the harness for this candidate.
A device client held alive across reinstallation remains unverified.
[Native lifecycle and disk readback](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13crt2-native-generation-registry.json)

Audit coverage remains 0 of 8 areas signed off, and the M14 roadmap
remains 10 of 17 (59%).

### Round 61 - two independent GPU owners on the current candidate

The stage13crt2 QEMU test ran x64 fixtures in the 7-Zip and Notepad++
AppIds with distinct expected pixel colors and two simultaneous
contexts. The second owner retained the same process/context handle
through first-app removal. Exact pixels were verified before stopping
its service and after reboot. The test recorded zero retained GPU
contexts. Reproduce with private_services1412_native.py --gpu
--image-revision stage13crt2, substituting stage13crt2 for stage13audit
in the harness. The fixture executes real VirGL work within each
AppId. Original render applications and physical graphics acceptance
remain open.
[Two-owner VirGL and service evidence](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13crt2-two-gpu-owners.json)

Audit coverage remains 0 of 8 areas signed off, and the M14 roadmap
remains 10 of 17 (59%).

### Round 62 - native WGL pixel and compositor checks

On stage13crt2 the Windows x64 WGL probe verified 96 readback pixels,
16 scissor readback pixels and 87,162 matching compositor pixels.
The second target survived two window resizes and removal of the
first context. Stale context operations were rejected, invalid
readback preserved the output buffer, and zero pages remained.
Run file_control1413_native.py --image-revision stage13crt2 --gpu
--wgl after allowing the new revision in that test harness.
This is a synthetic caller on QEMU virtio-gpu-gl-pci.
[WGL and compositor results](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13crt2-wgl-readback.json)

Audit coverage remains 0 of 8 areas signed off, and the M14 roadmap
remains 10 of 17 (59%).

### Round 63 - negative control for far-corner WGL readback

Changing only the expected far-corner pixel in a temporary copy of
wgl1413_probe.c made the exact round 62 guest fail with exit 102.
The host test reported failure and returned exit 1. The original
ISO and the initial positive report were retained. This validates
the readback assertion for this pixel, including propagation of a
failure from the guest to the test process.
[Mutation and observed exits](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13crt2-wgl-negative-oracle.json)

Audit coverage remains 0 of 8 areas signed off, and the M14 roadmap
remains 10 of 17 (59%).

### Round 64 - callback-free thread handoffs and contained CPU faults

On stage13crt2 the x64 thread fixture completed 32 CPU-only handoffs
per run and yielded opposite worker orders with reversed priorities.
Three repeat closes each retained zero managed pages. The separate
System Monitor diagnostic matched the runtime trace, including one
invalid-opcode and two page faults contained in user processes.
Reproduce with thread_native2.py --image-revision stage13crt2
--preemption --cycles 3 and isolation_diagnostic_native.py
--revision stage13crt2, adding that revision to each harness and
using the matching ISO name. Both ran with optimization enabled.
This does not cover every priority class, memory pressure condition
or cross-process scheduling workload.
[Scheduler and isolation observations](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13crt2-scheduler-isolation.json)

Audit coverage remains 0 of 8 areas signed off, and the M14 roadmap
remains 10 of 17 (59%).

### Round 65 - successful print queries omit job metadata

Classification: partial implementation, medium severity.
user/windows8/print1413.inc:35 drops the supplied document title when
starting a native job. Lines 74-78 return successful JOB_INFO_1 with
the ID and status populated and all other fields zero. The print
probe at tests/m14/print1413_probe.c:74 exercises ID and state, so its
passing result cannot establish broader JOB_INFO_1 compatibility.
The real IPPS submission and status operations remain valid within
their documented scope.

A standalone host test compiled the production StartDocPrinterW and
GetJobW bodies with their support routines. A controlled backend
returned job ID 5 and IPP state 9. StartDocPrinterW returned 5 but
passed a null pointer and zero length for the metadata despite a
nonempty document title. GetJobW succeeded and returned ID 5 and
status 0x1080 with null document, datatype and printer fields.
Reproduce by extracting from the first typedef in print1413.inc
through the line before f_SetJobW, providing a print_call1413 stub
that captures START and returns state 9 on RESULT, and calling
StartDocPrinterW with the title Audit and datatype RAW followed by
GetJobW level 1 with a full-size output buffer.

Remediation: carry real job metadata across the spool interface and
pack the supported JOB_INFO_1 fields and strings into the caller's
buffer with the correct size negotiation. Add tests for two titles
and a short buffer using an actual owned printer endpoint.

Audit coverage remains 0 of 8 areas signed off, and the M14 roadmap
remains 10 of 17 (59%).

### Round 66 - retain and return local print job metadata

The Windows spool adapter now copies the caller's UTF-16 title into
the native job. The accepted title stays attached to the submitted
job and is available only through the existing process-owned printer
handle and job ID. GetJobW level 1 now reports the needed buffer
length and returns the stored title, printer URI and RAW datatype
with pointers inside the caller's buffer.

The existing IPP and spool owner host suite passed, including owned
metadata readback and refusal after deletion. The native job-control
fixture now checks buffer sizing and two different titles. A clean
build and endpoint run of the updated native fixture remain open.
The title is retained locally. Sending it as IPP job-name and
returning other available remote job metadata remain open.

Audit coverage remains 0 of 8 areas signed off, and the M14 roadmap
remains 10 of 17 (59%).

### Round 67 - encode the real print title on the IPP wire

Print-Job now converts the owned UTF-16 title into bounded UTF-8 and
adds it as the IPP job-name operation attribute. Get-Job-Attributes
and Cancel-Job omit this field. The independent IPP byte oracle
checked a non-ASCII title and every shorter output capacity. The
transport test observed the exact name attribute in its HTTP body,
and the spool owner test verified the caller's title at submission.
The host suite also rejects overlong names and names on job queries.

Reproduce with py -3.10 -O tests/m14/ipp1413_host.py using the pinned
toolchain. The updated guest job-control test and real loopback IPPS
capture against a new build remain open.

Audit coverage remains 0 of 8 areas signed off, and the M14 roadmap
remains 10 of 17 (59%).

### Round 68 - native two-title IPPS job lifecycle

The clean build first found an uninitialized output parameter
warning treated as an error. After initialization, the fixed title
array exceeded the live low-memory limit. Metadata now uses one
page allocated on demand per active printer handle and reclaimed
on close. The build retained the 8 MiB limit and the corrected
candidate installed and booted twice in QEMU with its ISO removed.

The owned TLS loopback endpoint accepted two exact title attributes
and identical PDF hashes. The native caller verified requested
buffer size, printer URI, RAW datatype and original document title.
It queried task 1, deleted it and queried task 2. Zero managed pages
remained after the caller closed. Build stage13jobmeta with the IPPS
test distro, then run native1.py --stage 13 --image-revision
stage13jobmeta --profile compact and print1413_native.py
--image-revision stage13jobmeta --submit --job-control. The harness
uses the existing loopback certificate fixture.
[Exact build, boot and printer results](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13jobmeta-ipps-titles.json)

Audit coverage remains 0 of 8 areas signed off, and the M14 roadmap
remains 10 of 17 (59%).

### Round 69 - wrong-title control for native IPPS evidence

Replayed the exact round 68 case with only the second expected title
changed in the host harness. The first Print-Job and both job-control
requests returned HTTP 200. The second Print-Job returned HTTP 400,
the native caller exited 107, and the host test recorded failure
and exited 1. The accepted PDF was byte-identical to the positive
round's fixture. This establishes that the endpoint checks the title
in addition to the PDF body.
[Wrong-title control](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13jobmeta-ipps-negative-title.json)

Audit coverage remains 0 of 8 areas signed off, and the M14 roadmap
remains 10 of 17 (59%).

### Round 70 - two IPPS owners and untrusted certificate control

On stage13jobmeta, the loopback printer received eight PDF jobs
with the correct document titles and AppId-specific payload hashes.
The second app printed after removal of the first and after a cold
restart. The harness independently verified the kernel spool slots,
the title-storage pointers and transport state were cleared after
every completed client. The untrusted test endpoint received TLS
traffic but accepted zero jobs. Reproduce with print1413_native.py
--image-revision stage13jobmeta --submit --job-control --two-apps
--untrusted-first and the round 68 test distro and certificate fixture.
Original print clients and physical printers remain unverified.
[Two-owner print and certificate evidence](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13jobmeta-ipps-two-owners.json)

Audit coverage remains 0 of 8 areas signed off, and the M14 roadmap
remains 10 of 17 (59%).

### Round 71 - standard distro after print metadata repairs

The standalone checkout at 73d12d94 built stage13checked with the
ordinary Stage 13 distro manifest. QEMU and VMware independently
installed the same ISO and each started the installed disk twice
with the ISO disconnected. VMware also installed the pinned
original MSI and opened, moved and closed the application window.
Secure Boot was disabled in the VMware starter. Physical device
and complete original application acceptance remain open.
Reproduce with the round 47 and 48 commands substituting
stage13checked and omitting --boot-only from vmware4.py.
[Standard distro observations](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13checked-standard-media.json)

Audit coverage remains 0 of 8 areas signed off, and the M14 roadmap
remains 10 of 17 (59%).

### Round 72 - current USB and legacy BIOS install

QEMU installed stage13checked from the raw USB IMG via xHCI under
UEFI and from the ISO using SeaBIOS. Each installed guest then
booted from disk twice with its installation medium disconnected.
Reproduce with native1.py --stage 13 --image-revision stage13checked
--profile compact using --media usb and then --firmware bios in
separate runs. Physical USB boot and Secure Boot remain open.
[USB and SeaBIOS reports](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13checked-usb-bios.json)

Audit coverage remains 0 of 8 areas signed off, and the M14 roadmap
remains 10 of 17 (59%).

### Round 73 - stock Secure Boot refusal of the current candidate

The exact stage13checked ISO passed VMware with Secure Boot off
in round 71. A fresh copy of the same VMware starter with stock
Secure Boot enabled reported Unsigned and Image DENIED. No kernel
entry was observed and the prior VM inventory was unchanged.
Independently comparing the ISO El Torito FAT image with the USB
GPT EFI partition showed identical bytes. Their boot program has
a zero PE certificate table. This is a confirmed qualification
failure for stock VMware Secure Boot. The USB media was inspected
but the VMware refusal was observed from ISO. A Dell Precision
7520 boot, especially with Secure Boot disabled, remains unverified.
[Current ISO and USB inspection](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13checked-secure-boot-refusal.json)

Audit coverage remains 0 of 8 areas signed off, and the M14 roadmap
remains 10 of 17 (59%).

### Round 74 - early UEFI diagnostics visible without a serial port

The loader now prints its entry and any pre-ExitBootServices
failure to the validated firmware console. It stops using the
console ahead of the first ExitBootServices attempt. The standard
stage13bootdiag raw USB installed under QEMU OVMF and the VM booted
the installed disk twice with USB detached.

For the negative case package the same BOOTX64.EFI and KERNEL.ELF
using media.fat32 and media.gpt but omit INIT.BIN. Boot it with
OVMF and use a QMP screendump after the serial log reports
LOADER_REJECT: open boot file. Omit isa-debug-exit to retain the
failure screen. Both the serial output and the observed screen
showed the loader start and the file-open failure. This does not
identify the cause on the physical Dell or cover failure after
firmware handoff.
[QEMU USB report](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13bootdiag-usb.json)
[Observed firmware screen](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13bootdiag-missing-init.png)

Audit coverage remains 0 of 8 areas signed off, and the M14 roadmap
remains 10 of 17 (59%).

### Round 75 - current Secure Boot payload verification build blocker

Classification: partial implementation, high severity for a signed
release. The owner-enrolled M4.5 tooling at tools/build/secure.py:51
compiles the historical non-streaming loader. The current loader uses
kernel streaming. boot/uefi/stream10.inc:4 intentionally rejects the
combination of ENGINE_M10 and ENGINE_SECURE_PAYLOAD. The historical
verification call at boot/uefi/loader.c:129 also expects the whole-file
buffer that the streaming path does not create.

Reproduce with pinned Clang, --target=x86_64-pc-windows-msvc,
-std=c17 -ffreestanding -fsyntax-only -Iinclude and a temporary include
directory containing build.h with a BUILD_ID definition. Compile
boot/uefi/loader.c with -DENGINE_M10, then add -DENGINE_SECURE_PAYLOAD.
Observed exit codes were 0 and 1. The latter emitted the deliberate
streaming-verifier error and the two missing-buffer diagnostics.

Remediation: bind authenticated digests to the exact header and
segment bytes consumed by the streaming loader and to the init bytes
it hands off. Reuse the incremental SHA-256 support, with no second
unverified read of executable bytes. Qualify both installer and
installed EFI loaders, reject changed payloads in disposable enrolled
firmware, and verify a separately trusted signing path on physical
hardware. Signing only the existing EFI binary would not establish
kernel and init authenticity.

Audit coverage remains 0 of 8 areas signed off, and the M14 roadmap
remains 10 of 17 (59%).

### Round 76 - streaming loader builds with payload authentication

The authenticated loader now hashes the kernel sequentially, including
the buffered ELF header, and copies each segment from the exact
bytes fed into that hash. It compares the final digest and verifies
the init payload before handing control to the kernel. The legacy
whole-file loader uses the same verification routine. The ordinary
streaming path retains its existing direct segment reads.

Both authenticated loader variants compiled and linked as x64 EFI
applications with pinned Clang and LLD under warnings-as-errors.
The smoke check supplied placeholder digest declarations, so this is
build evidence only. Reproduce by compiling loader.c, payload_trust.c,
runtime/sha256.c, runtime/memory.c and handoff.S for
x86_64-pc-windows-msvc with ENGINE_SECURE_PAYLOAD, then repeat with
ENGINE_M10. Provide build.h and payload-digests.h in a temporary
include directory and link with subsystem efi_application, entry
efi_main and no default libraries.

Signing and packaging an exact M14.13 distro, testing a trusted
boot and tampered payloads, and qualifying installation and physical
firmware remain open. No signing policy or trust enrollment was
changed in this round.

Audit coverage remains 0 of 8 areas signed off, and the M14 roadmap
remains 10 of 17 (59%).

### Round 77 - streaming verification with actual M14.13 payloads

The streaming verifier booted the exact round 74 kernel and init in
QEMU with Secure Boot off and OVMF in Setup Mode. Flipping the last
byte of either file independently caused loader exit 69 and no kernel
entry. The same EFI verifier was used in all three cases. Its
embedded SHA-256 values were generated from the unmodified files.
The old success message called this a signed loader even when the
test image was unsigned. The runtime and historical test now use
LOADER_PAYLOAD_SHA256_OK and check firmware policy separately.

Reproduce by compiling and linking the round 76 streaming loader
with the normal Stage 13 live defines from tools/build/m2.py, plus
ENGINE_SECURE_PAYLOAD. Generate payload-digests.h from the actual
live KERNEL.ELF and INIT.BIN, package the verifier and those payloads
onto a USB IMG, and repeat with the final byte of each input flipped
individually. Use pinned secure OVMF code, disposable Setup Mode
variables and QEMU xHCI. Require kernel entry only for the original
bytes. Enrollment, verified signed installation and physical Secure
Boot remain open.
[Observed digests and traces](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13bootdiag-streaming-digests.json)

Audit coverage remains 0 of 8 areas signed off, and the M14 roadmap
remains 10 of 17 (59%).

### Round 78 - signed streaming boot under owner-enrolled OVMF

A fresh disposable code-signing certificate was enrolled using the
existing TCG-only M4.5 enroller and a temporary OVMF variable store.
The pinned SignTool signed the round 77 streaming verifier. A copy
of that variable store was supplied to each new QEMU instance.
The xHCI USB with the signed verifier and unchanged M14.13 payloads
entered the kernel under SecureBoot=1 and SetupMode=0. The unsigned
verifier received Access Denied from firmware. The same signed
verifier refused both one-byte payload changes with exit 69.

Reproduce round 77 using the existing secure.py enrollment header
and tests/m45/firmware/enroll.c, but sign the current streaming
loader with the ephemeral certificate via owner.sign_image.
Give only disposable QEMU instances copies of the enrolled vars.
The certificate is test-specific. This proves an authenticated
live boot with enrolled virtual firmware. Installed-disk signing
and boot, stock OEM trust and the physical Dell remain open.
[Owner-enrolled boot observations](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13bootdiag-enrolled-secure-boot.json)

Audit coverage remains 0 of 8 areas signed off, and the M14 roadmap
remains 10 of 17 (59%).

### Round 79 - installed disk boots with an enrolled signing key

A disposable clone of the round 74 installed disk booted twice to
the desktop under QEMU SecureBoot=1 and SetupMode=0 without installer
media. The installed-mode EFI verifier used new digests computed from
the exact files on its EFI partition. In particular, installed INIT.BIN
differs from live INIT.BIN and needs its own digest. No host firmware
or original fixture disk was modified.

To reproduce, clone the stage13bootdiag compact USB installation with
qemu-img. Locate the ESP by its GPT type GUID and extract KERNEL.ELF
and INIT.BIN from FAT. Repeat the round 78 compilation and signing
without ENGINE_SETUP_MEDIA75 and with those installed digests. Replace
the EFI partition on the clone with a FAT volume containing the signed
loader and the unchanged installed kernel, init and ENGINE.DSK. Boot
from that disk twice using the same disposable enrolled OVMF variables.
The installer did not write the signed loader in this test. Building
installation media that deploy it automatically, OEM trust and the
physical Dell remain open.
[Installed-disk observations](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13bootdiag-enrolled-installed-disk.json)

Audit coverage remains 0 of 8 areas signed off, and the M14 roadmap
remains 10 of 17 (59%).

### Round 80 - installer deploys the signed loader

The M14 media builder accepts an explicit owner EFI builder for an
isolated revision. The installed loader binds the compact kernel and
installed init bytes. The live loader independently binds the live
kernel and init, which incorporate the installer payload. The manifest
records both signed EFI hashes. The ordinary build path remains unsigned.

The stage13enrolled raw USB booted and installed in QEMU using
disposable owner-enrolled OVMF variables. The installer reported
M6_INSTALL_PASS. With USB retained, the recovery loader chain-started
the installed loader, which failed fixed kernel allocation. After
disconnecting USB the untouched disk written by the installer
booted twice with Secure Boot enabled and verified both payloads.
The direct boot used the enrolled policy template without the
installer boot entry and normal disk discovery. The retained-USB
restart is a confirmed open failure, so this is not full installation
acceptance. Stock OEM trust and the physical Dell remain open.
[Signed installation and disk-only traces](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13enrolled-signed-install.json)

Audit coverage remains 0 of 8 areas signed off, and the M14 roadmap
remains 10 of 17 (59%).

### Round 81 - retained-USB memory guard rejected

An experimental guard reserved the possible installed kernel range
before firmware LoadImage and would free it before StartImage.
On a fresh signed stage13chainfix installation in enrolled QEMU,
firmware returned EFI_NOT_FOUND for the reservation before the disk
loader was loaded. The disk loader still failed its fixed allocation.
This rules out a repair that protects the range only around LoadImage.
The unsuccessful guard was reverted. The serial log reported the
loader rejection before the host QMP disconnect.

The current boot option uses a file-only UEFI path in bootentry72.inc.
With matching USB attached, firmware can select the live loader
before chain-starting the disk loader. Investigate using the real
installed ESP device path or inspecting the pre-chain memory map.
Direct disk boot after disconnecting USB remains verified in round 80.
[Failed guarded-restart evidence](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13chainfix-retained-usb-retest.json)

Audit coverage remains 0 of 8 areas signed off, and the M14 roadmap
remains 10 of 17 (59%).

### Round 82 - GPT-bound startup option and one-shot restart

The authenticated loader can now register a UEFI path naming the
installed GPT EFI partition. The host test independently decoded
the partition node and checked foreign entry preservation and
idempotence. The first signed build reached 0x8008b0 and was refused
by the existing 8 MiB live limit. Size optimization of the live
desktop restored a build within that limit.

The signed stage13direct build installed in QEMU, but OVMF kept
selecting the original USB entry after reset. Updating BootOrder
alone caused repeated restarts. The follow-up now requests BootNext
only when it creates a direct entry, so the same entry cannot cause
another automatic reset on later boots. The host test passed again.
A new signed installation run is required to verify the one-shot
restart with USB retained.
[Observed restart failure](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13direct-retained-usb-restart.json)

Audit coverage remains 0 of 8 areas signed off, and the M14 roadmap
remains 10 of 17 (59%).

### Round 83 - BootNext restart still repeated in enrolled QEMU

The clean signed stage13bootnext build installed successfully.
Firmware repeatedly chose the file-only BootE000 entry, even
after the new GPT-bound entry and BootNext were written. The
serial trace recorded repeated automatic restarts and no installed
desktop. The host timed out after the guest did not consume the
previous pointer edge. The automatic reset and target-bound
registration changes were reverted. Disk-only Secure Boot
from round 80 remains the verified path.

Reproduce with b8c036cf using the round 80 owner-signed build and
enrolled QEMU setup with revision stage13bootnext. Leave USB
attached during the installer restart. Future diagnosis should
inspect the firmware variable store and memory map across a reset.
[BootNext failure evidence](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13bootnext-retained-usb-retest.json)

Audit coverage remains 0 of 8 areas signed off, and the M14 roadmap
remains 10 of 17 (59%).

### Round 84 - failed restart variables match the installed GPT

Read the disposable OVMF vars.fd from round 83 after QEMU exited.
The authenticated variable store contained thirteen BootE001
records and thirteen BootNext records. In each series twelve
records had state 0x3d and the last had state 0x3f. BootNext
contained E001, and the active BootOrder began with E001 then E000.
The E001 hard-drive node named GPT partition 2, starting at LBA
10240 and covering 262144 sectors. Its unique GUID and bounds
matched the installed disk's EFI partition exactly.

Reproduce by reading the copied authenticated OVMF store after
the round 83 run. Select BootOrder, BootNext and BootE001 records
under the EFI global variable GUID, then decode the hard-drive node
and compare it with the target GPT entry. This establishes that the
write persisted and that a wrong partition GUID or range did not
cause the observed failure. Why firmware continued to select E000
remains open. No reset logic was changed in this round.
[NVRAM and GPT readback](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13bootnext-nvram-readback.json)

Audit coverage remains 0 of 8 areas signed off, and the M14 roadmap
remains 10 of 17 (59%).

### Round 85 - correct the Secure Boot installer test environment

Rounds 80 through 84 require a scope correction. The UI harness at
tests/m74/ui.py:81 overwrites bytes reserved for its empty-variable
template. Running with Python optimization disabled its guard and
overwrote the enrolled store's initial record. The round 80 installer
trace actually shows SecureBoot=0, although its separate direct
disk-only probes show SecureBoot=1. The earlier standalone live,
tamper and installed-disk probes bypassed the UI harness and retain
their recorded scope.

The corrected test installed the enrolled store after constructing
the UI fixture and left Python assertions enabled. With 128 MiB the
stage13enrolled medium stopped at allocate low pages before setup.
With 512 MiB the exact signed medium installed in QEMU, booted the
installed loader after a restart with USB attached, and then booted
twice with USB detached. Each successful boot trace reports
SecureBoot=1 and SetupMode=0. This verifies the default signed
installation path on this virtual profile. Lower-memory support and
physical device qualification remain open.
[Corrected Secure Boot installation evidence](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13enrolled-verified-install-512.json)

Audit coverage remains 0 of 8 areas signed off, and the M14 roadmap
remains 10 of 17 (59%).

### Round 86 - actual Windows driver imports and M14.13 acceptance

Extracted current AMD64 imports from four Windows system drivers with
the llvm-readobj adjacent to pinned Clang. Compare each import by
provider and symbol against driver_import1413 in
user/windows8/loader141.inc:144. The static match counts do not measure
ABI correctness or vendor driver compatibility. The unresolved counts
establish that these four binaries cannot reach DriverEntry through
the current resolver. No driver binary was loaded in this check.

| Driver | Matched | Unresolved |
| --- | ---: | ---: |
| usbaudio2.sys | 7 | 63 |
| winusb.sys | 3 | 53 |
| hidclass.sys | 12 | 149 |
| stornvme.sys | 0 | 25 |

[Per-symbol results and original file hashes](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/m14-13-original-driver-import-coverage.json)

| Current acceptance criterion | Established evidence | Open work |
| --- | --- | --- |
| Original callers perform real device work | Synthetic native device and WDM workflows, original 7-Zip and SQLite application paths | Original device callers and original privileged driver contracts |
| Two owned apps remain independent through lifecycle changes | VirGL and IPPS tests through app removal and reboot | Update and fault coverage for supported device profiles, with original callers |
| Reset, fault and stale-handle behavior | Native USB detach, WGL invalid handle, WDM cancellation and mocked generation guard mutation | Live old-generation device client across reinstall, allocation failures and physical recovery |
| Resource arbitration and reclamation | HDA exclusivity, simultaneous VirGL contexts and per-owner IPPS cleanup | Measure the remaining CPU, RAM, VRAM, DMA and latency cases on supported profiles |
| Privileged and global driver contracts | Static resolver inventory above and isolated synthetic software-driver execution | WDF binding, USB/class contracts and Storport support with real driver and device lifecycle tests |
| Release and physical qualification | Standard QEMU and VMware installation and enrolled 512 MiB QEMU Secure Boot | Exact final release matrix, standard OEM trust, physical Dell boot, source and website publication |

No overall M14.13 percentage follows from these criteria. The M14
roadmap still records 10 of 17 closed (59%). Repository audit coverage
remains 0 of 8 areas signed off.

### Round 87 - original WinUSB rejected before its entry point

The standard stage13checked candidate refused the exact local AMD64
winusb.sys from round 86 with STATUS_ENTRYPOINT_NOT_FOUND. The
first unresolved import was ntoskrnl.exe!ExReleaseFastMutexUnsafe.
The caller continued and completed its separate native software-driver
request, cancellation and removal-lock checks with zero retained
pages. This demonstrates honest refusal of this driver rather than
working WinUSB device I/O. The full import list in round 86 still
defines the remaining integration scope.

Reproduce with file_control1413_native.py --image-revision
stage13checked --driver --reference-driver winusb. The audit applied
the equivalent driver and revision substitution to that harness in
memory and ran under Python optimization.
[Original WinUSB refusal report](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13checked-winusb-native-refusal.json)

### Round 88 - close WDM removal admission atomically

The private WDM adapter released the caller reference before marking
the object removed. That left a window for a new acquisition between
the two atomic operations. The adapter now drops the caller and
initial owner references in the same compare-exchange that closes
admission. An existing outstanding request can still release its
reference, and removal waits for that final release.

A standalone x64 executable using the production header passed tests
for close with an outstanding reference, rejection of a subsequent
acquire, final release, repeated close, the xHCI close path that does
not drop a caller reference, and immediate completion with no other
references. Guest verification is pending. This repairs a shared
driver lifecycle primitive. WinUSB still needs the missing mutex and
framework exports.
[Windows remove-lock contract](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/wdm/nf-wdm-ioreleaseremovelockandwait)

### Round 89 - WDM and USB removal regression on a clean build

The stage13wdm standard ISO from 9a9678e9 installed in QEMU and
booted disk-only twice. The synthetic x64 driver exercised concurrent
remove-lock acquisition, completion of an outstanding request and
cancellation. Admission stayed closed, teardown retained zero pages,
and a separate request succeeded after cancellation. Real WinUSB
was still rejected at the fast mutex import. The xHCI tests also
passed during active BOT and UAS disconnect, freeing 7 and 8 DMA
pages and reading fresh replacement payloads across reboot.

Reproduce with native1.py on stage13wdm, then file_control1413_native.py
--image-revision stage13wdm --driver --reference-driver winusb
(admit the new revision in that test), and usb_transfer_detach1413_native.py
with and without --uas. This records the lifecycle correction and
leaves original driver support open.
[WDM and USB results](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdm-removal-and-usb.json)

### Round 90 - private driver fast mutex synchronization

Added ExAcquireFastMutexUnsafe and ExReleaseFastMutexUnsafe to the
private x64 driver resolver. An atomic flag grants exclusive ownership,
contending threads suspend in the existing wait path, and only the
owner can release. Recursive use terminates with a diagnostic. The
private interface has no foreign kernel APC or IRQL model. The regular
ExAcquireFastMutex and ExReleaseFastMutex entry points remain absent.

Four native host threads exercised the production atomic helpers for
40,000 critical sections. The shared counter matched, no overlap
was observed, and non-owner and repeated release were denied. The
check loaded a DLL built with the pinned compiler from a temporary
source including wdm1413.h. Guest verification is pending. The
remaining WinUSB imports and framework behavior remain open.
[Microsoft fast mutex contract](https://learn.microsoft.com/en-us/windows-hardware/drivers/kernel/fast-mutexes-and-guarded-mutexes)


### Round 91 - fast mutex on an installed QEMU guest

A clean build of 764f18a1 installed at 128 MiB and booted twice
from disk with installer media removed. The x64 WDM fixture
confirmed that the dispatch thread held the mutex while its worker
started and that the worker observed the protected state after
acquiring the mutex. The same run verified pending I/O, cancellation,
and teardown with zero retained driver pages.

The original WinUSB binary was rejected before DriverEntry at
ntoskrnl.exe!KeLeaveCriticalRegion. Its execution and hardware
operation remain unverified.

Reproduce with native1.py --stage 13 --image-revision stage13mutex
--profile compact, followed by file_control1413_native.py
--image-revision stage13mutex --driver --reference-driver winusb.
[QEMU boot and WDM results](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13mutex-native-wdm.json)


### Round 92 - negative guest test for driver synchronization

On the exact stage13mutex ISO from round 91, removed only the dispatch
thread's fast mutex acquire and release from the temporary guest fixture.
The worker still used the real mutex. The guest probe exited with 89
(serial code 0x59), the failure at the pending request for control code
0x80002014 in tests/m14/wdm_driver1413_probe.c. The harness rejected the
run and emitted no passing report. The temporary source was restored
byte for byte. The mutated Driver1413.sys SHA-256 was
a61298eb3ce07ee07e10c609a9ca4535d3c38d99b79682d14339452c6c279f0c.

To reproduce, use the round 91 build, remove the two calls in the
dispatch path only, and run file_control1413_native.py --image-revision
stage13mutex --driver. Compare wdm-driver-serial.log with the exit code
above. Original WinUSB execution remains open.


### Round 93 - attribution of original driver rejection

The WDM test runner previously selected the first Unsupported import
line anywhere in caller output. This could attribute another image's
diagnostic to the original driver. The runner now requires the
diagnostic immediately after the mapping of DriverUnsupported1413.sys.
The guest probe separately requires STATUS_ENTRYPOINT_NOT_FOUND for
that same path. This was an evidence attribution weakness.

The actual stage13mutex WinUSB caller log passed the tightened check
with KeLeaveCriticalRegion. Moving the diagnostic away from the mapped
driver and replacing the mapped image name both failed when exercising
the exact runner check against the recorded log. This is a replay of
caller output from round 91. Original privileged driver execution,
physical qualification and repository-wide audit closure remain open.
The M14 roadmap still records 10 of 17 stages closed (59%).


### Round 94 - kernel APC prerequisite for original WinUSB

Classification: partial implementation. The native runtime implements
user APC queuing and alertable delivery (kernel/windows8/process.c
1813-1844 and user/windows8/sync142.inc 66-84). The private driver
resolver (user/windows8/loader141.inc 162 onward) does not expose
critical regions. Source inspection found no normal or special kernel
APC delivery model backing those routines. The installed-guest WinUSB
run in round 91 independently reached that missing import.

Severity: high for original WinUSB acceptance. Implement nested
per-thread critical regions with deferred user and normal kernel
delivery and preserved special kernel APC delivery. Test nested enter
and leave, cross-thread independence, delivery on final leave and
worker teardown before exposing the imports. WDF binding, USBD and
the real transfer/removal checks remain separate dependencies of that
same acceptance criterion.

Repository audit coverage remains 0 of 8 areas signed off. The M14
roadmap still records 10 of 17 stages closed (59%).
[Windows critical-region contract](https://learn.microsoft.com/en-us/windows-hardware/drivers/kernel/critical-regions-and-guarded-regions)


### Round 95 - fresh WDM inputs and evidence

The WDM guest runner now chooses new buffered and pending request
inputs for each run. The report records both. On the exact stage13mutex
ISO from round 91, buffered input 998376865 returned 1996753731 and
pending input 218939553 returned 218939590, with zero retained driver
pages and the same original WinUSB rejection.

The runner clears its previous WDM logs and import sidecar before
building the fixture. A controlled early build failure left neither
a stale WDM log nor a previous passing report and preserved an
unrelated file. The M14 roadmap remains 10 of 17 stages closed (59%).
[QEMU results](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13mutex-random-wdm.json)


### Round 96 - the device generation host test now exercises GPU dispatch

The previous host fixture defined ENGINE_SETUP_MEDIA75, which
excluded the installed GPU dispatch even though GPU appeared in its
syscall enum. The fixture now compiles the installed branch extracted
from kernel/windows8/process.c and exercises creation and clearing
while current, then rejects the same clear after generation change
and on an unreadable generation record. It checks that only the
current request reaches the mock backend.

Run py -3.10 tests/m14/device_generation1413_host.py. The regular run
passed. Removing only the GPU generation guard from the source read
by the fixture made the generated executable abort at the stale
clear assertion. The production source was left intact. This is
dispatch coverage with a mocked generation store and GPU backend.
Native retention of a live old-generation GPU client across an actual
reinstall remains unverified. M14 roadmap progress remains 10 of 17 (59%).


### Round 97 - background device requests after bundle removal

Installation generations intentionally persist after removal. The
device gate compared the generation alone, so a surviving background
service could still pass it after removal of its bundle directory.
Foreground clients block maintenance via w8_pending. Background
services do not.

The production gate now requires the bundle directory for background
requests. The host regression preserves the generation record while
removing the simulated directory. GPU and audio requests are denied.
The previous gate fails the stale GPU clear assertion and the new
gate passes. Run py -3.10 tests/m14/device_generation1413_host.py.
The test uses production dispatch with simulated storage and device
backends. A live QEMU reinstall and teardown test remains open.
M14 roadmap progress remains 10 of 17 (59%).


### Round 98 - clean QEMU build of the background device gate

Built stage13retire from 9ccdfd10 in a clean detached checkout.
The 128 MiB QEMU installation and two subsequent disk-only boots
passed. Reproduce with native1.py --stage 13 --image-revision
stage13retire --profile compact. This covers boot and installation
of the revised kernel. Removal of an active service's own bundle
and its device reclamation still require direct guest evidence.
M14 roadmap progress remains 10 of 17 (59%).
[Clean-build boot results](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13retire-qemu-boot.json)


### Round 99 - QEMU VirGL A/B regression on stage13retire

On the exact ISO from round 98, two independently installed packages
ran private service fixtures with different rendered colors and two
concurrent GPU contexts. App A's repair was interrupted, retried and
verified. App B retained the same GPU owner/handle across removal of
A. B's service verified pixels and stopped, then passed again after
reboot. No GPU context remained. Reproduce with
private_services1412_native.py --gpu --image-revision stage13retire.
This run kept B active during A's removal. Retiring an active A
and reinstalling A with its old service still present remain open.
M14 roadmap progress remains 10 of 17 (59%).
[VirGL A/B results](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13retire-virgl-two-apps.json)


### Round 100 - maintenance refuses a live same-app service

A first test that expected uninstall to start with a live same-app
service observed no installer start. The Windows maintenance launch
path in kernel/windows8/process142.inc explicitly returns V6_BUSY for
a live space with the same product root. The test now checks the
actual busy contract, including an unchanged app receipt and both
unchanged GPU contexts. It then stops A, verifies that A's context
alone was released, retries removal and checks B's pixels and service
through reboot. The installed stage13retire guest passed.

The desktop previously displayed a generic task failure on V6_BUSY.
The Windows Apps maintenance handler now asks users to close the app
and stop its background services. The QEMU run used the existing ISO
and proves the maintenance behavior. The updated wording still needs
a fresh image if a screenshot of that notice is required. Test with
private_services1412_native.py --gpu --image-revision stage13retire
--remove-active-gpu-service. Old-generation device handles forced
past maintenance admission and original WinUSB remain open.
M14 roadmap progress remains 10 of 17 (59%).
[Active service removal results](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13retire-active-service-removal.json)


### Round 101 - live-peer reinstall acceptance remains open

Extended the A/B guest observer with --reinstall-with-live-gpu-peer.
It requires the original MSI review, App A's durable generation at
each lifecycle boundary, the original DLL digest after reinstall and
the same App B GPU context throughout. It has a separate report path
from the verified active-removal test.

Two runs reached confirmed App A removal with App B still active
but failed the observer's input synchronization during the original
MSI chooser. The default observer waited for all guest CPUs to halt
despite the live service. The experimental flow now waits on input
queue consumption during the picker. A subsequent run timed out
earlier, while starting the second private service, after its child
process had been created. None of these runs proves reinstall.
The new mode passed Python syntax validation. M14 roadmap progress
remains 10 of 17 (59%).


### Round 102 - original console binary and live-service timeout

On the exact stage13retire ISO, installed 7-Zip from the original MSI
in a fresh copy of the compact native disk. Read 7z.exe from that disk
and compared its SHA-256 with the package provenance. Windows Apps
then started the original binary. Its format and codec inventory
listed the loaded app-local 7z.dll, and the protected process exited
with code zero. The output also records two unavailable
NtSetInformationFile lookups. The result is a native console
execution check, with no archive round-trip in this run.

Reproduce from the stage13retire compact baseline with Windows Apps
controls 12001 and 12003 to install, then 12005 to run the console.
Inspect the image using tests/m7/session.py document and compare with
third_party/7zip/provenance.json.

The separate live-peer reinstall attempt from b25332d8 again timed
out before maintenance. App B's first service child exited zero and
its next child was created in the same foreground task, which never
completed within 300 seconds. A full reinstall with B live remains
unverified. M14 roadmap progress remains 10 of 17 (59%).
[Original console output and status](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13retire-original-7zip-console.json)


### Round 103 - live reinstall separated from service-start diagnosis

Two more installed QEMU runs passed service startup and App A
removal with the peer still active. Both opened the native MSI
chooser (serial purpose 9), then failed to find the original MSI row.
Typing the Downloads path without an idle wait and clicking the
Downloads shortcut reproduced the failure. No reinstall started.
The observer now reports a missing picker row directly instead of
waiting for a Next control that may not be present. It also writes
the guest status, console, serial tail and live GPU owner/handle
pairs when a foreground Windows task times out.

Python syntax validation passed. Live peer reinstall remains
unverified. M14 roadmap progress remains 10 of 17 (59%).


### Round 104 - live-peer reinstall from a stopped checkpoint

Cloned the disk of the prior removal attempt after its VM stopped.
On stage13retire, verified A was absent and B was installed, started
B's GPU service again, reviewed the original 7-Zip MSI and installed
A through Windows Apps. The original 7-Zip DLL digest matched, the
generation increased by one and B retained the same GPU owner/handle.
B verified pixels and stopped, with zero GPU contexts remaining.

The picker probe found the original MSI already visible in Downloads
on this disk. The observer now selects the visible row directly and
only changes folders when the row is absent. To reproduce the
checkpoint check, clone the owned disk identified in the report,
start B in QEMU using the stage13retire VirGL setup, select the
original MSI from Downloads and compare the durable generation and
original DLL digest. A continuous run from initial installation
through both removal and reinstall remains pending. In this run B
was restarted between removal and reinstall. M14 roadmap progress
remains 10 of 17 (59%).
[Live-peer reinstall checkpoint results](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13retire-live-reinstall-checkpoint.json)


### Round 105 - continuous GPU peer across removal and reinstall

The full observer again opened the MSI chooser but failed to select
its row. A separate run reused the verified installed disk from
round 104 and exercised both maintenance operations in one boot.
Started B's GPU service, removed A, then closed Windows Apps via
the native window close control and reopened it through Start.
The fresh Windows Apps window selected the bundled original 7-Zip
MSI. Installed A via controls 12001 and 12003 and compared the
generation record and SHA-256 of the installed 7z.dll. B retained
the same process and GPU handle across both operations, verified
its pixels, and released all GPU contexts when stopped.

Reproduce from the completed round 104 disk with stage13retire,
QEMU VirGL and 128 MiB. Start B through its service-start fixture,
remove A through Installed apps, reopen Windows Apps, reinstall
using the default package, and stop B with its service-stop fixture.
Use input-queue consumption rather than waiting for all CPUs to halt
while B is active. The report identifies the exact cloned source.
This is a continuous remove/reinstall check from an installed
checkpoint. A full cold-start observer using the chooser remains
unverified, as does original privileged driver execution.
M14 roadmap progress remains 10 of 17 (59%).
[Continuous peer results](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13retire-continuous-peer-reinstall.json)


### Round 106 - full installed VirGL lifecycle

The cold-start two-app observer passed from the clean stage13retire
installation. It installed both original MSI packages, exercised
separate rendered colors, interrupted and retried A's repair,
confirmed that A could not be removed while its service was active,
and stopped A. B kept the same process and GPU handle across A's
removal and reinstall. The persistent generation sequence was
1, 1, 2 and the reinstalled 7-Zip DLL matched the package digest.
B verified pixels before stopping and after reboot. No GPU context
was retained.

Reopening Windows Apps after removal uses the normal default-MSI
entry point established in round 105. Reproduce with
private_services1412_native.py --gpu --image-revision stage13retire
--remove-active-gpu-service --reinstall-with-live-gpu-peer. The
report hashes the exact observer. The separate chooser issue, original
privileged drivers, physical qualification and release closure remain
open. M14 roadmap progress remains 10 of 17 (59%).
[Full VirGL lifecycle results](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13retire-full-virgl-lifecycle.json)


### Round 107 - original driver memory comparison contract

Added RtlCompareMemory to the private ntoskrnl resolver. The
implementation returns the length of the common byte prefix, including
zero for an empty comparison. This satisfies one previously unresolved
import from the captured original WinUSB binary.

Compiled the exact production function into a temporary DLL and
compared it against Windows ntdll RtlCompareMemory with 4,096 generated
pairs of buffers, seed 14912500489293358835. Lengths were 1 through
8,192 bytes, with either a random changed byte or entirely equal
buffers. Both implementations also returned zero for length zero.
Guest binding of this export is still pending. The WinUSB critical
region and WDF/USBD contracts remain open. M14 roadmap progress
remains 10 of 17 (59%).
[Windows RtlCompareMemory contract](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/wdm/nf-wdm-rtlcomparememory)


### Round 108 - native verification of driver memory comparison

Built stage13compare in a clean detached checkout from 62972e90.
Installed the image in 128 MiB QEMU and booted twice without the
installer. The synthetic x64 driver imported RtlCompareMemory through
ntoskrnl and called it during actual buffered I/O. It verified every
possible first mismatch offset in a 32-byte buffer, full equality
and a zero-length comparison. The buffer contents derive from the
randomized caller input. Worker mutex, cancellation and remove-lock
regressions passed. The original WinUSB image still failed before
DriverEntry at KeLeaveCriticalRegion.

Reproduce with native1.py --stage 13 --image-revision stage13compare
--profile compact, then file_control1413_native.py --image-revision
stage13compare --driver --reference-driver winusb. M14 roadmap
progress remains 10 of 17 (59%).
[Installed QEMU and WDM results](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13compare-wdm-native.json)


### Round 109 - shared USB descriptor bounds and USBD lookups

USB enumeration and the private Windows driver loader now use the
same length validation for descriptor headers. The loader resolves
USBD_ParseDescriptors and USBD_ParseConfigurationDescriptorEx from
usbd.sys. It checks the guest buffer range, advances by validated
descriptor lengths and returns the first matching descriptor at or
after the requested start. Interface queries support independent
number, alternate setting, class, subclass and protocol filters.

Compiled the exact driver parsing code and shared header into a
temporary DLL. 1,024 generated configurations (seed
12171574440076422277) matched independently calculated offsets for
both exports. The test rejected inaccessible tails, out-of-range
starts, invalid filter values, zero entries and overlong entries.
The guest address validation syscall was simulated in this host
test. A fresh QEMU guest import and the native USB regressions
still require execution. These two imports cover descriptor lookup;
original driver start and actual WinUSB transfer remain open.
M14 roadmap progress remains 10 of 17 (59%).
[USBD descriptor contracts](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/usbdlib/nf-usbdlib-usbd_parsedescriptors)


### Round 110 - installed guest USBD and native USB regression

The stage13usbd image from clean source d104ae5c installed in QEMU at
128 MiB and passed two disk-only boots. The x64 private driver
resolved both descriptor exports directly from usbd.sys and
executed nine accepted and rejected lookup cases during DriverEntry.
The original WinUSB driver still stopped before DriverEntry at
KeLeaveCriticalRegion. The synthetic driver passed the prior
buffered I/O, mutex and cancellation checks too.

On the same image, hot detach during active BOT and UAS storage
transfers reclaimed exactly seven and eight DMA pages respectively.
Each replacement device imported a fresh random 3,072-byte payload,
verified byte for byte after reboot, with both backing images
unchanged.

Reproduce with native1.py --stage 13 --image-revision stage13usbd
--profile compact, then file_control1413_native.py --image-revision
stage13usbd --driver --reference-driver winusb, and
usb_transfer_detach1413_native.py --image-revision stage13usbd both
with and without --uas. This records the descriptor and native USB
paths. Original WinUSB transfers and physical-device qualification
remain unverified. M14 roadmap progress remains 10 of 17 (59%).
[Installed USBD and USB results](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13usbd-native-usb.json)


### Round 111 - same stage13usbd ISO in VMware

Generated the standard VMware starter from the exact ISO verified
in round 110. The harness independently verified the embedded ISO
hash against the build manifest and installed at 128 MiB using
ordinary guest input. The original 7-Zip MSI installed and its
original file manager opened, moved and closed successfully. The
installed disk also passed two separate starts with the ISO removed.
Both hypervisors reported the same ISO hash and build identity.

Reproduce with vmware_starter14.py --stage 13 --image-revision
stage13usbd and vmware4.py --stage 13 --image-revision stage13usbd.
This was the standard UEFI starter with Secure Boot disabled.
Physical qualification and original privileged driver operation
remain open. M14 roadmap progress remains 10 of 17 (59%).
[VMware results](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13usbd-native-vmware.json)


### Round 112 - xHCI short control replies

The existing xHCI control path waited only on the Status Stage TRB
and accepted short completion as success. A descriptor caller
could parse bytes beyond the actual reply from the zeroed buffer.
Control IN now requests a separate completion on a short Data Stage
and rejects it even after successful Status Stage completion. Both
wait pointers are cleared on timeout and completion.

A compiled host check of the actual control routine against simulated
TRB events verified full and zero-byte success and short reply,
residual status, stall and timeout rejection. The stage13usbctl ISO
from clean source 603e5c15 installed and booted twice from disk in
QEMU. Active BOT and UAS disconnect and fresh replacement passed with
seven and eight DMA pages reclaimed, respectively. Random imported
bytes were still identical after reboot.

Reproduce with native1.py --stage 13 --image-revision stage13usbctl
--profile compact, followed by usb_transfer_detach1413_native.py
--image-revision stage13usbctl both with and without --uas. Short
events were simulated separately; no physical short-reply trace
was collected. M14 roadmap progress remains 10 of 17 (59%).
[Intel xHCI specification](https://www.intel.com/content/dam/www/public/us/en/documents/technical-specifications/extensible-host-controler-interface-usb-xhci.pdf#page=471)
[QEMU USB results](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13usbctl-native-usb.json)


### Round 113 - counted GUID conversion for private drivers

Moved the existing COM GUID grammar into a shared bounded parser.
The private driver resolver now exposes RtlGUIDFromString with
counted UTF-16 input and guest read/write range checks. It converts
the Microsoft mixed-endian binary layout and copies it to the caller
after successful parsing.

Compiled the exact wrapper and parser into a temporary DLL with
simulated address checks. Compared 5,120 accepted and invalid inputs
built from 1,024 random GUIDs against Windows ntdll, seed
1247969695914088046. Status codes and successful bytes matched.
For invalid inputs, Engacer leaves the output untouched, whereas
the observed Windows implementation sometimes wrote a prefix before
returning an error. The COM call uses the same canonical grammar as
before. A rebuilt guest driver import and COM regression remain
pending. Original WinUSB execution remains open.
M14 roadmap progress remains 10 of 17 (59%).
[Windows RtlGUIDFromString contract](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/wdm/nf-wdm-rtlguidfromstring)


### Round 114 - installed WDM and COM GUID verification

The clean stage13guid ISO from c56f852a installed at 128 MiB and
booted from disk twice. The native x64 test driver resolved
RtlGUIDFromString via ntoskrnl and checked exact binary byte order,
rejection of invalid digits with unchanged output and rejection of
a truncated counted string. Previously verified USBD lookups and
WDM request tests passed on the same image.

The full two-app services and COM broker regression passed.
Inspection showed that its existing broker marker did not exercise
CLSIDFromProgID itself. The test fixture now runs that existing
registry-to-GUID assertion in service clients too. A separate boot
from a clone of the completed regression disk ran the new
service-reopen.exe fixture for B and emitted the distinct
M1411_PRIVATE_PROGID_GUID_PASS marker.

Reproduce with native1.py --stage 13 --image-revision stage13guid
--profile compact, file_control1413_native.py --image-revision
stage13guid --driver --reference-driver winusb, and
private_services1412_native.py --image-revision stage13guid.
Original WinUSB still fails at KeLeaveCriticalRegion. M14
roadmap progress remains 10 of 17 (59%).
[Installed driver and COM results](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13guid-native-driver-and-com.json)


### Round 115 - exact accepted media at the publication boundary

The M14 publisher previously compared the build identifier across
acceptance, visual review and the asset list. Starting with M14.13,
it also binds the accepted ISO hash to the build manifest and release
asset and binds the accepted VMware archive hash to the release asset.
Asset preparation checks the accepted ISO hash as well. Earlier
stage acceptance formats remain supported. A missing acceptance
report produces an explicit local validation error.

The committed M14.12 acceptance record and local build/starter
manifests passed the new media comparison. Changing the selected
ISO hash, VMware ZIP hash or canonical qualification each failed
under Python optimization. The M14.13 validation-only command
reached the local missing-acceptance check before any GitHub call.
No M14.13 acceptance report was created. M14 roadmap progress
remains 10 of 17 (59%).


### Round 116 - driver error translation

The private driver path already returns STATUS_INVALID_DEVICE_REQUEST,
STATUS_DATA_ERROR and STATUS_DELETE_PENDING, but the ntdll translator
returned ERROR_MR_MID_NOT_FOUND for all three. The mappings now agree
with Windows (1, 23 and 5 respectively).

Compiled the exact old and new translators and compared the new one
against Windows ntdll on 52 inputs, including wrapped NT statuses.
The old implementation returned 317 for each of the three driver
statuses, and the new implementation passed. No guest build of this
change has been tested. DbgPrintEx remains unresolved for original
WinUSB. The existing user-mode vDbgPrintExWithPrefix export is
silent because the protected runtime has no attached kernel
debugger. This does not establish driver diagnostic output.
M14 roadmap progress remains 10 of 17 (59%).


### Round 117 - native driver error translation

The stage13status image from cb202a7c installed in QEMU at 128 MiB
and booted twice from disk. In the installed guest, the x64 caller
resolved RtlNtStatusToDosError through the normal ntdll export.
It translated the data error from an oversized driver completion
and the delete-pending error from acquisition after remove-lock
shutdown. Output buffers and completion lengths were checked.
A direct translation of STATUS_INVALID_DEVICE_REQUEST also passed.

The first version attempted to obtain that third status by opening a
missing driver image. This terminated the caller with the image-read
diagnostic instead of returning the intended status, so the final
fixture uses a direct translation for that value. The report hashes
the exact guest caller source, independently of the ISO source ID.

Reproduce with native1.py --stage 13 --image-revision stage13status
--profile compact, then file_control1413_native.py --image-revision
stage13status --driver --reference-driver winusb. Original WinUSB
still stopped before DriverEntry at KeLeaveCriticalRegion. M14
roadmap progress remains 10 of 17 (59%).
[Installed status translation results](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13status-native-wdm.json)


### Round 118 - recoverable missing driver image

Round 117 found that an absent private driver image terminated the
calling Windows process. Initial file lookup and open failures can
now return from the driver loader and reset its admission state.
A missing image returns STATUS_OBJECT_NAME_NOT_FOUND. The first
build exceeded the existing 1 MiB runtime link boundary. Applying
Clang size optimization to the M14 loader function brought it
within the original bound without changing the address limit.

The clean stage13missing image from a04b8219 installed at 128 MiB
and booted twice from disk. In QEMU the test caller requested a
missing driver, received the expected status with unchanged input,
then handled a separate unresolved import and completed normal WDM
I/O. The original WinUSB driver still failed at KeLeaveCriticalRegion.
Other malformed PE paths were outside this test.

Reproduce with native1.py --stage 13 --image-revision stage13missing
--profile compact, then file_control1413_native.py --image-revision
stage13missing --driver --reference-driver winusb.
M14 roadmap progress remains 10 of 17 (59%).
[Installed missing-driver test](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13missing-native-wdm.json)


### Round 119 - recoverable malformed driver headers

The private loader now closes its file and returns invalid image
format when its initial DOS, PE or optional-header checks or section
table reads fail. The normal executable loader retains its fatal
diagnostics. The clean stage13badpe image from af5e3453 installed
at 128 MiB and completed two disk-only QEMU boots.

The installed app requested three independent bad images. An invalid
signature, a PE offset beyond EOF and a truncated optional header
all returned STATUS_INVALID_IMAGE_FORMAT with the request input
unchanged. The same caller then completed normal WDM work and
continued after rejecting the original WinUSB import. The report
identifies the three test inputs by SHA-256. Deeper malformed images,
including invalid relocations and callback RVAs, remain outside this
check. Original WinUSB still stops at KeLeaveCriticalRegion.

Reproduce with native1.py --stage 13 --image-revision stage13badpe
--profile compact, then file_control1413_native.py --image-revision
stage13badpe --driver --reference-driver winusb.
M14 roadmap progress remains 10 of 17 (59%).
[Installed invalid-image regression](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13badpe-native-wdm.json)


### Round 120 - recoverable unmapped driver section rejection

Additional validation failures before image mapping now return
STATUS_INVALID_IMAGE_FORMAT on the private driver path. The QEMU
stage13sections ISO from clean source 7ff323c4 installed at 128 MiB
and booted twice from disk. A native x64 test caller requested a
driver with the wrong subsystem, a driver with a writable executable
section, and a driver with section data beyond EOF. All three were
rejected with unchanged input. It then exercised normal driver I/O
in the same process, with zero retained pages. The three earlier
header cases and the missing-file check passed again.

Reproduce with native1.py --stage 13 --image-revision stage13sections
--profile compact, then file_control1413_native.py --image-revision
stage13sections --driver --reference-driver winusb. These cases stop
before mapping. Post-mapping relocation and import table failures
still need separate lifecycle work. Original WinUSB remains blocked
at KeLeaveCriticalRegion. M14 roadmap progress remains 10 of 17 (59%).
[Installed invalid section results](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13sections-native-wdm.json)


### Round 121 - relocation failure after driver mapping

The loader bounds each relocation block and target before use.
For private drivers, relocation failure now unmaps the image and
clears its module slot using the same cleanup as an unavailable
import. On the clean stage13reloc ISO, a native caller requested a
driver with an undersized relocation block and another with an
unsupported relocation type. Both were mapped then rejected with
STATUS_INVALID_IMAGE_FORMAT and unchanged input. The same caller
completed valid driver I/O, with zero retained pages in total.

QEMU and VMware independently installed the same ISO and booted
twice without it. The original 7-Zip MSI and file manager also
passed in VMware, exercising an ordinary Windows image on the
shared loader. Original WinUSB still stops at KeLeaveCriticalRegion.

Reproduce with native1.py --stage 13 --image-revision stage13reloc
--profile compact, file_control1413_native.py --image-revision
stage13reloc --driver --reference-driver winusb, and
vmware_starter14.py / vmware4.py --stage 13 --image-revision
stage13reloc. M14 roadmap progress remains 10 of 17 (59%).
[Installed QEMU and VMware results](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13reloc-native.json)


### Round 122 - native event signaling with prior state

NtSetEvent now signals the existing kernel-backed Windows event
and can return its old state in the same syscall. The kernel checks
that it can copy the old state to the caller before signaling.
Win32 SetEvent continues to use the same event path without a
prior-state pointer.

The clean stage13event image from 4dfed0e5 installed in QEMU at
128 MiB and completed two disk-only boots. A native x64 probe
verified notification and synchronization event behavior, old state,
a null output, an invalid output that left the event unsignaled,
and a closed handle. The same outcomes were checked against Windows
ntdll directly. The normal private driver tests passed as well.

Reproduce with native1.py --stage 13 --image-revision stage13event
--profile compact, then file_control1413_native.py --image-revision
stage13event --driver --reference-driver winusb. Driver-supplied
KEVENT pointers, dispatcher-object type errors outside the tested
profile, and original WinUSB remain open.
M14 roadmap progress remains 10 of 17 (59%).
[Windows native event contract](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/ntifs/nf-ntifs-zwsetevent)
[Installed event and WDM check](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13event-native.json)

### Round 123 - WDM buffered-response mutation

Classification: genuine buffered callback for the supported software
fixture. The wider foreign hardware driver contract is partial and remains
unverified for actual device requests from WinUSB. Severity: high for
treating this fixture as a hardware-driver acceptance gate.

Using the installed stage13event image from 4dfed0e5, change only
`*buffer=*buffer*2+1;` to `*buffer=*buffer*2+2;` in
`tests/m14/wdm_driver1413_fixture.c:117` in a disposable checkout.
Run `py -3.10 -O tests/m14/file_control1413_native.py --image-revision
stage13event --driver --reference-driver winusb` against the compact baseline.
The independent caller check in `tests/m14/wdm_driver1413_probe.c:142`
exited with 81 (0x51), and the host runner exited with 1. Restore the
fixture and repeat the same command. The new randomized buffered value
365311786 produced 730623573, and the runner reported zero retained pages.

The executable named 7zFM.exe on this test disk is the compiled probe
from `tests/m14/file_control1413_native.py:98`. The loader wording
"Mapped original image" identifies mapped PE bytes and supplies no
third-party provenance. The original Microsoft binary in this run
was WinUSB, which stopped at KeLeaveCriticalRegion before DriverEntry.

Keep this test as a software callback regression. Require separate
completion evidence from an unmodified driver and a real device before
closing the hardware-driver gate. M14 roadmap progress remains 10 of 17
(59%). This round verifies one callback and does not close an audit area.

[Mutation serial log](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13event-wdm-mutation.log)
[Restored fixture result](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13event-wdm-recheck.json)

### Round 124 - measured WDM result in the report

The host previously populated the buffered result with the expected
arithmetic. The guest checked the actual response before exiting, as
verified by the mutation in round 123, but the JSON gave readers no
observable value to compare. The x64 probe now prints the actual
response and the host requires exactly one measurement and checks it
against the randomized input. The report identifies the caller as a
compiled test probe.

The same installed QEMU stage13event image from 4dfed0e5 passed
file_control1413_native.py --image-revision stage13event --driver
--reference-driver winusb under Python optimization. The probe submitted
33609537 and observed 67219075. Teardown retained zero pages. WinUSB
again stopped at KeLeaveCriticalRegion. No additional closure gate is
satisfied. M14 roadmap progress remains 10 of 17 (59%).

[Measured report](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13event-wdm-measured.json)

### Round 125 - measured pending and removal-drain responses

The pending software request and the request completed while removal
waited now emit separate guest measurements. The host checks both
against the randomized input. The prior pending output field held the
calculated expectation, although the guest checked its actual response.
Classification: genuine completion for the software fixture. Severity:
low for the report provenance gap now corrected.

Reproduce on the installed stage13event compact image with
`py -3.10 -O tests/m14/file_control1413_native.py --image-revision
stage13event --driver --reference-driver winusb`. Results from both
paths were 659365775 for input 659365738, with zero retained pages.
WinUSB was still rejected before DriverEntry. Cancellation remains a
separate guest check, and hardware-driver completion remains open.
M14 roadmap progress remains 10 of 17 (59%).

[Measured report](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13event-wdm-pending-measured.json)

### Round 126 - reject success without exactly one WDM completion

Classification: genuine completion-count enforcement for the app-private
software request. The runtime condition in user/windows8/loader141.inc:754
requires one completion before publishing the response. The fixture
exercises success return and a modified system buffer with no completion
and with two completions. In both cases the guest caller observed
STATUS_INVALID_DEVICE_REQUEST, zero bytes written and its output sentinel
intact. This covers false success for the software request boundary.

Reproduce on the installed stage13event compact image with
`py -3.10 -O tests/m14/file_control1413_native.py --image-revision
stage13event --driver --reference-driver winusb`. QEMU passed and
retained zero app pages. Original WinUSB stopped before DriverEntry.
Keep the negative cases in the software suite. Privileged driver
completion remains open. M14 roadmap progress is 10 of 17 (59%).

[Completion-count report](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13event-wdm-completion-count.json)

### Round 127 - ReleaseDC window argument on Windows

Static review flagged user/windows8/painting144.inc:8 because ReleaseDC
discards the HWND and finds the display context by handle and calling
thread. In a Windows host check, two fresh hidden STATIC windows A and B
were created on one thread with CreateWindowExW. GetDC(A) returned a
common DC. ReleaseDC(B, dc) returned 1 and the subsequent ReleaseDC(A, dc)
returned 0. Both windows were destroyed. This reproduces the observable
behavior of the Engacer path for a mismatched valid HWND on the same thread.
The published signature describes the window whose DC is released.

Classification: genuine release implementation by static inspection,
with the mismatched-window case consistent with the Windows reference.
No production change is warranted on the basis of this case. The Windows
experiment does not exercise Engacer end to end or establish class or
private DC compatibility. M14 roadmap progress remains 10 of 17 (59%).

[ReleaseDC reference](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-releasedc)

### Round 128 - window pixel format survives DC replacement

Classification: partial WGL implementation with a false success on a
second window format assignment. Severity: medium. Before fc4834a6,
user/windows8/wgl1413.inc:32 stored the format only on the current DC.
A second DC for the same window could therefore set the format again.
The repair puts the format on the window and preserves the existing
offscreen DC path. The probe in tests/m14/wgl1413_probe.c:78 attempts a
second assignment, releases the first DC and renders using the second.

Run file_control1413_native.py --image-revision stage13event --gpu --wgl
with the updated probe against the old installed compact image. The guest
exits 109 at the duplicate-assignment check. Build stage13pixfmt from
fc4834a6 and run native1.py --stage 13 --image-revision stage13pixfmt
--profile compact before rerunning the WGL probe with stage13pixfmt.
QEMU installed the new image, booted twice without installer media,
and the WGL probe passed with 12 swaps, 87162 matching compositor pixels
and zero retained app pages. This remains a color and presentation test
on VirGL. Original rendering callers and physical GPUs still require
acceptance. M14 roadmap progress is 10 of 17 (59%).

[Windows SetPixelFormat contract](https://learn.microsoft.com/en-us/windows/win32/api/wingdi/nf-wingdi-setpixelformat)
[Before-fix serial evidence](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13event-wgl-format-before.log)
[Installed compact baseline](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13pixfmt-compact.json)
[WGL result](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13pixfmt-wgl.json)

### Round 129 - exact WGL candidate media on VMware

The same stage13pixfmt ISO from fc4834a6 passed the normal blank-disk
VMware installation and two boots with the ISO disconnected. The build
ID and ISO SHA-256 match the QEMU compact result. The enabled-device
starter ran with standard UEFI and Secure Boot off. The pinned original
7-Zip MSI installed and its file manager opened, moved and closed.
This verifies normal use of an original Windows GUI executable on this
image. WGL acceleration was tested on QEMU VirGL in round 128.

Reproduce with vmware_starter14.py --stage 13 --image-revision
stage13pixfmt and tests/m14/vmware4.py with the same arguments.
Physical hardware, signed release boot and original hardware-driver
completion remain open. M14 roadmap progress is 10 of 17 (59%).

[Exact VMware report](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13pixfmt-vmware.json)

### Round 130 - original SQLite transaction on the WGL candidate

Classification: genuine native execution of the unmodified x64 SQLite
shell and persistent filesystem operations for this workload. On the
same ISO used in rounds 128 and 129, seed 3618247091 produced 65 rows
matching both the Windows vendor binary and the independent query.
The database extracted from the stopped VM passed integrity_check.
Committed rows were present and the rolled-back deletion left row 65
intact. The archived vendor binary is pinned by archive and PE digests.

Reproduce with py -3.10 -O tests/m14/original_sqldiff_audit.py
--revision stage13pixfmt --compare --capture-pipe --sqlite-shell
--sqlite-write --seed 3618247091 after preparing the compact baseline.
The tested runner allowed this image revision in memory. The same
revision has been added to the checked-in runner. This is a new
dataset for an already-tested application. Compatibility with
additional vendor apps and device drivers remains open. M14 roadmap
progress is 10 of 17 (59%).

[Original SQLite transaction evidence](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13pixfmt-original-sqlite-write.json)

### Round 131 - original pdftotext fixed-address image rejected

Classification: partial x64 PE loader compatibility, medium severity.
The previously untested Xpdf pdftotext 4.00 shipped with Git for Windows
ran on Windows without arguments, printed its usage, and exited 99.
The installed stage13pixfmt guest launched the picker job, then rejected
the exact same executable before mapping it. SHA-256:
252d2b345662ba6d3705d79d53dad059aa8ef14f9dcf3afe015facbf1ca995e0.

PE machine is 0x8664, preferred base 0x400000, SizeOfImage 0x17d000,
and the base relocation directory is absent. The loader check in
user/windows8/loader141.inc:608-615 uses the shared low fixed range in
include/engine/windows8.h:14-17, which ends at 0x420000. The executable
needs the range through 0x57d000 exclusive. The failure is explicit.
Extend the legitimate fixed-image range only after checking kernel
page-table boundaries, conflicting mappings and image permissions.
Then retest actual PDF conversion with a generated input.

Reproduce with the no-argument executable picker path in
tests/m14/original_sqldiff_audit.py on stage13pixfmt. Use
C:/Program Files/Git/mingw64/bin/pdftotext.exe instead of the SQLite
archive member and require the Windows exit 99 plus
Usage: pdftotext [options]. This audit adapted the harness in memory.
A separate Git LFS attempt hit the harness's 8 MiB disk-readback cap
before guest launch. It produced no app-compatibility result.
M14 roadmap progress is 10 of 17 (59%).

[Original pdftotext startup evidence](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13pixfmt-original-pdftotext-before.json)

### Round 132 - fixed PE expansion intersects the BIOS disk layout

A full private 2 MiB page-table span is structurally compatible with
the page-table index in kernel/windows8/process.c, but the installed
BIOS image cannot carry the resulting kernel at its existing LBAs.
A clean build of d34ad8c9 successfully linked the installed ELF with
the writable segment at 0x600000 and end at 0x7b4950. It then failed
the physical bounds check in tools/build/bios.py:18. The maximum in
tools/build/m6.py:84 is tied to the installed BIOS raw kernel at
LBA 2112 and the ESP at LBA 10240. An uncoordinated bound increase
would overlap the ESP. The production change was reverted.

Classification remains partial x64 PE loader compatibility. Remediation
requires coordinating the installed BIOS storage layout or changing the
BIOS load format to avoid storing zero-filled gaps. Then validate both
firmware paths on the same media and rerun the original executable.
The ordinary build layout is preserved. M14 roadmap progress is
10 of 17 (59%).

### Round 133 - fixed PE mapping with unchanged BIOS disk layout

The installed kernel now reserves 0x400000 through 0x57ffff for
x64 fixed-base images. The BIOS bundle stores 3702784 bytes of the
5472256-byte memory image. The BIOS loader clears the omitted zero
tail after E820 validation and checks the full image CRC before
handoff. BIOS kernel LBA 2112 and ESP LBA 10240 remain unchanged.

Build dfeb0c2b as stage13fixedpe. Run native1.py --stage 13
--image-revision stage13fixedpe --profile compact with default UEFI
and with --firmware bios. Both installed the same ISO and completed
two disk-only boots. The address-range host test passed with M14,
with M14 setup, and without M14.

Run original_sqldiff_audit.py --revision stage13fixedpe --startup-exe
"C:/Program Files/Git/mingw64/bin/pdftotext.exe" --startup-text
"Usage: pdftotext [options]". The guest mapped the original image
at the previously rejected address. It stopped before entry with
missing Windows imports, including RegEnumValueA and several CRT
functions. Classification: genuine fixed mapping and partial
application compatibility. Actual PDF conversion remains open.
M14 roadmap progress is 10 of 17 (59%).

[UEFI result](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13fixedpe-uefi.json)
[SeaBIOS result](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13fixedpe-bios.json)
[Original pdftotext result](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13fixedpe-pdftotext-imports.json)

### Round 134 - ANSI directory imports use live path state

GetCurrentDirectoryA now reads the same process working directory as
GetCurrentDirectoryW and converts through the configured ANSI codec.
GetSystemWindowsDirectoryA uses the same compatibility path as its W
form. Eight host checks exercised the exact helper bodies and codec,
including a multibyte path, a short buffer and rejected pointers.

The installed stage13ansipath image from 0c78e72a passed the compact
QEMU installation and two disk-only boots. Compile
tests/m14/ansi_directory_probe.c as a freestanding AMD64 Win32 console
PE with entry and the declared kernel32 imports. Run it with
original_sqldiff_audit.py --revision stage13ansipath --startup-exe
ansi-directory-probe.exe --startup-text M14_ANSI_DIRECTORY_PASS.
The test-built probe passed on Windows and in Engacer, including
matching A/W strings and the short-buffer result.

Repeat the same runner with the unmodified Git for Windows
pdftotext.exe and the expected text "Usage: pdftotext [options]".
The two directory imports no longer appear in the unresolved list.
Other Win32 and CRT imports still prevent entry. Classification:
genuine directory APIs within the tested profile, partial application
compatibility. M14 roadmap progress is 10 of 17 (59%).

[QEMU compact](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13ansipath-compact.json)
[Directory probe](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13ansipath-directory-probe.json)
[Original pdftotext](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13ansipath-pdftotext-imports.json)

### Round 135 - same-media firmware and original application regression

The stage13ansipath ISO built from 0c78e72a passed installation and
two disk-only starts on QEMU UEFI, QEMU SeaBIOS and VMware UEFI.
The three reports carry the same build ID and SHA-256. VMware
installed the pinned original 7-Zip MSI and opened, moved and closed
its file-manager window. Secure Boot was off. No privileged driver
or physical hardware acceptance follows from these checks.

The original SeaBIOS invocation failed before launch because
tests/m14/native1.py generated a 33-character workspace suite name
for a valid image revision and profile. The runner now shortens
only oversized suite names and preserves the report directory.
The same invocation then passed. M14 roadmap progress is 10 of 17 (59%).

[QEMU SeaBIOS](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13ansipath-bios.json)
[VMware UEFI and original 7-Zip](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13ansipath-vmware.json)

### Round 136 - exact USB image installs on virtual xHCI

The raw stage13ansipath USB IMG built from 0c78e72a installed in
QEMU over xHCI with UEFI, then the installed disk booted twice with
the USB installer disconnected. Build ID and ISO hash match round 135.
The USB file hash was checked independently against the result.
Reproduce with py -3.10 -O tests/m14/native1.py --stage 13
--image-revision stage13ansipath --profile compact --media usb.
The virtual route is verified. Physical USB boot on the Dell
Precision 7520 and OEM Secure Boot remain open. M14 roadmap
progress is 10 of 17 (59%).

[Exact USB IMG report](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13ansipath-usb.json)

### Round 137 - WinUSB direct import gap by provider

Static inventory of the Windows host binary matches the SHA-256 from
the guest reference runs. Compare pe() in tools/m14/inventory.py with
the explicit user-mode driver resolver in user/windows8/loader141.inc:223.
Of 56 unique imports per provider, 9 have explicit resolver entries
and 47 do not. NT exports account for 7 matches and 36 gaps. USBD has
2 matches and no gaps. HAL, WPP recorder and WDF loader have 1, 5 and 5
gaps respectively. The JSON preserves the individual symbols and
whether they are direct or delayed. Name matches are only a static
upper bound on the verified ABI. The WDF function table brings
additional runtime dependencies beyond the import table.

Classification: partial driver compatibility, high severity if
presented as working WinUSB. The first observed QEMU failure at
KeLeaveCriticalRegion is consistent with the inventory. Normal kernel
APC delivery, nesting and ownership need real scheduler and lifecycle
semantics. The existing user APC queue in kernel/windows8/process.c
does not supply these contracts. The next acceptance work needs the
driver runtime and WDF request/device lifecycle plus independently
observed hardware I/O and cancellation. M14 roadmap progress is
10 of 17 (59%).

[Exact static gap](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/winusb-private-resolver-gap.json)
[Critical region semantics](https://learn.microsoft.com/en-us/windows-hardware/drivers/kernel/critical-regions-and-guarded-regions)

### Round 138 - native performance counter for HAL and Win32

The private HAL import KeQueryPerformanceCounter and Win32 QPC now
read the same guest HPET counter exposed by the kernel. Frequency
is derived from the HPET period register. The prior Win32 adapter
returned a scheduler-derived millisecond value and a constant 1 kHz.
The coarse timeout and wall-clock paths retain their existing contract.

Build 26219631 as stage13counter. Install with native1.py --stage 13
--image-revision stage13counter --profile compact and run
file_control1413_native.py --image-revision stage13counter --driver
--reference-driver winusb. The installed x64 probe confirmed that the
counter advanced, the HAL driver could omit the frequency pointer,
and the driver-reported frequency matched Win32. QEMU installed and
booted twice without media. Driver teardown retained zero pages.

Classification: genuine timer contract on the tested HPET profile.
This addresses the sole HAL import in the round 137 static inventory.
WinUSB still stops before DriverEntry at KeLeaveCriticalRegion. No
hardware transfer or physical-device qualification follows.
M14 roadmap progress is 10 of 17 (59%).

[Microsoft HAL counter contract](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/wdm/nf-wdm-kequeryperformancecounter)
[Installed compact baseline](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13counter-compact.json)
[HAL and Win32 guest check](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13counter-wdm.json)

### Round 139 - missing HAL counter negative control

The round 138 probe and software driver were run against the older
stage13ansipath image. The test runner was adapted in memory to
select the same counter fixture options for the earlier image.
The guest mapped the fixture driver, reported hal.dll!KeQueryPerformanceCounter
as unresolved and exited 121 (0x79) at the counter check. The host
runner returned 1. This is the expected failure for a missing import.
The same probe passes on stage13counter. No production code was changed.

Classification: the native regression detects this absent HAL contract.
Original WinUSB still requires the other contracts in round 137.
M14 roadmap progress is 10 of 17 (59%).

[Before-fix serial evidence](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13ansipath-hal-counter-before.log)
[After-fix report](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13counter-wdm.json)

### Round 140 - scheduler-backed driver events and VMware startup race

KeInitializeEvent, KeSetEvent, and KeWaitForSingleObject now use real
kernel events for the supported private WDM profile. The native driver
checked notification and automatic reset behavior, an unsignaled bounded
wait, prior signal state, an unregistered dispatcher object and a worker
signal. The test rejects a failed worker wait even if the worker later
completes its IRP. Objects are closed after workers and unload finish.
This profile accepts nonalertable KernelMode waits and SetEvent without
a priority boost or IRQL handoff. Other dispatcher types and inline
inspection of the Windows event header are outside the profile.

The runtime initially exceeded its existing 1 MiB bound. Optimizing
the M14 loader translation unit for size let the image build without
increasing the bound. Build b2cb86ba as stage13kevent and reproduce
with native1.py --stage 13 --image-revision stage13kevent --profile
compact, then file_control1413_native.py --image-revision stage13kevent
--driver --reference-driver winusb. The final guest test used the
stricter fixture from this audit commit. QEMU installed and booted
twice without media. Driver teardown retained zero pages.

The VMware starter installed and ran original 7-Zip, but one disk
boot failed with M3_SMP_FAIL CPU quiesce. The AP previously published
mailbox completion before its quiescent state, while the BSP checked
the state as soon as it saw completion. Commit d68cb435 reverses
that publication order and masks interrupts before acknowledgement.
A fresh image must verify the fix. Original WinUSB still stops at
KeLeaveCriticalRegion. M14 roadmap progress is 10 of 17 (59%).

[Driver event semantics](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/wdm/nf-wdm-keinitializeevent)
[QEMU compact](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13kevent-compact.json)
[Driver event check](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13kevent-wdm.json)
[VMware failure report](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13kevent-vmware-first.json)

### Round 141 - fresh image verifies the AP acknowledgement repair

Build be8f57e8 as stage13quiesce. The repaired application processor
publishes its quiescent state before the release store acknowledging
the BSP. QEMU and VMware independently installed the same ISO and
completed two disk-only boots. VMware also installed the original
7-Zip MSI and moved and closed its file manager. VMware used ordinary
UEFI with Secure Boot off.

Reproduce with native1.py --stage 13 --image-revision stage13quiesce
--profile compact, and vmware_starter14.py plus vmware4.py with stage 13
and the same revision. Classification: genuine repair of the observed
SMP acknowledgement ordering race. This regression run does not
qualify every SMP profile or physical hardware. M14 roadmap progress
remains 10 of 17 (59%).

[QEMU compact](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13quiesce-compact.json)
[VMware install and disk boot](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13quiesce-vmware.json)

### Round 142 - cumulative WDM regression on the SMP repair image

The installed stage13quiesce ISO from be8f57e8 passed the cumulative
private WDM suite. It included eight malformed PE inputs, successful
compiled fixture execution with fresh randomized values, missing and
duplicate completion rejection, cancellation, native and driver event
checks and the HAL counter. Teardown retained zero app pages. The ISO
SHA-256 and build ID match both firmware reports in round 141.
Reproduce with file_control1413_native.py --image-revision
stage13quiesce --driver --reference-driver winusb after the compact
baseline. Earlier feature selections remain available for reproducing
the historic tests. Original WinUSB stops at KeLeaveCriticalRegion.
M14 roadmap progress remains 10 of 17 (59%).

[Cumulative WDM report](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13quiesce-wdm.json)

### Round 143 - false success from inconsistent synchronous IRP status

Classification: partial WDM implementation, medium-severity false
success for malformed software driver callbacks. The original completion
gate in user/windows8/loader141.inc used the IRP status after one
completion even if synchronous dispatch returned an error. It also
accepted synchronous success after the driver marked the IRP pending.
The repaired private dispatch path requires matching statuses on
synchronous completion and a valid worker-backed pending result when
the pending bit is set.

On the installed stage13quiesce image the new guest probe exited 122
(0x7a) when the failed dispatch leaked a successful result. With
44200c11 built as stage13irp the cumulative suite passed and both
malformed callbacks returned STATUS_INVALID_DEVICE_REQUEST with zero
bytes and the caller output unchanged. Teardown retained zero pages.
QEMU installed the new ISO and booted twice without media.

Reproduce with file_control1413_native.py --image-revision
stage13quiesce or stage13irp --driver --dispatch-status-check
--reference-driver winusb, using the corresponding installed compact
baseline. Original WinUSB still stops at KeLeaveCriticalRegion.
M14 roadmap progress is 10 of 17 (59%).

[Microsoft WDM completion guidance](https://learn.microsoft.com/en-us/windows-hardware/drivers/kernel/different-ways-of-handling-irps-cheat-sheet)
[Before-fix serial evidence](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13quiesce-irp-status-before.log)
[Installed compact baseline](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13irp-compact.json)
[After-fix WDM result](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13irp-wdm.json)

### Round 144 - private driver pool backed by resident pages

The supported zero-initialized, non-executable private pool profile
uses resident pages mapped by the kernel for the owning process.
ExAllocatePool2 rejects unsupported required flags, zero size or tag,
requests above 64 KiB, and requests beyond 16 live slots. The matching
ExFreePoolWithTag checks the base and tag before releasing mappings.
Outstanding slots are released after workers and unload complete.
The profile has no paged, executable or arbitrary kernel-address pool.

The fixture fills all 16 slots, checks alignment and zero contents,
checks quota failure and writes a sentinel before freeing and
reallocating a slot. Each load intentionally leaves one allocation
for teardown. Subsequent requests in the same process repeat the
full quota check. Process teardown retained zero pages.

Build 74db68dc as stage13pool, install and boot it twice with
native1.py --stage 13 --image-revision stage13pool --profile compact,
then run file_control1413_native.py --image-revision stage13pool
--driver --dispatch-status-check --reference-driver winusb. QEMU
passed. Classification: genuine resident allocation and cleanup
within the supported driver runtime. Original WinUSB is still
rejected before DriverEntry. M14 roadmap progress is 10 of 17 (59%).

[Microsoft pool contract](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/wdm/nf-wdm-exallocatepool2)
[Installed compact baseline](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13pool-compact.json)
[Private pool result](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13pool-wdm.json)

### Round 145 - signed installation with disposable Secure Boot enrollment

An isolated build of 333bc137 used the existing streaming EFI builder
with a disposable test certificate. The QEMU OVMF firmware and its
fresh enrolled variable store were separate from host firmware.
The ordinary xHCI USB installation and both disk-only boots passed at
512 MiB. All four loader entries reported SecureBoot=1 and SetupMode=0.
The enrolled store was copied after creating the UI guest fixture.
The test ran with Python assertions enabled.

The enrolled firmware rejected the matching unsigned development
ISO at the firmware entry with Access Denied. Independent hashes
match both signed artifacts. The temporary signing key was removed.
This establishes owner-enrolled virtual Secure Boot for this image.
Physical Dell qualification and factory OEM trust remain open.

Reproduce by building M45 for the test helper, calling secure.prepare
with a unique work name, booting its enrollment ISO in pinned OVMF
secure firmware with SMM, and building stage13poolsec with
m6.build and owner.streaming_efi_builder. Apply the enrolled variables
after the UI fixture is constructed, run the native1 xHCI test with
512 MiB, and require the enabled-policy marker for every loader
entry. M14 roadmap progress is 10 of 17 (59%).

[Signed media and firmware-policy evidence](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13poolsec-enrolled-boot.json)

### Round 146 - release source-digest check survives Python optimization

Classification: partial release verification, high severity. The shared
publish check in tests/m12/verify_components.py:17 used assert for both
the Git blob and working-file digests. publish14.py delegates source
verification to that helper. Python -O removed the assertions, and the
old helper accepted an all-zero SHA-256 for user/windows8/loader141.inc.

Explicit exceptions now reject empty input, missing blobs and
mismatched Git or working-file digests. Under Python -O, the authentic
single-file input passed, a wrong digest and a missing path failed,
and an injected wrong working-file digest failed. The complete signed
stage13poolsec manifest verified 893 actual inputs against Git and
disk. Replacing the loader digest in that manifest with zeros failed.

Reproduce with PYTHONPATH including tests/m12 and call
verify_components.git_inputs with source_sha256 from
dist/m14stage13poolsec-build-manifest.json under py -3.10 -O. Replace
the digest for user/windows8/loader141.inc with 64 zeros for the
negative case. This checks source integrity, independently of native
capability acceptance. M14.13 remains open and M14 roadmap progress
is 10 of 17 (59%).

### Round 147 - randomized VirGL compute readback and teardown repair

Classification: genuine native driver self-test and partial GPU compute
coverage. The original demonstration compiled a fixed shader and
compared real readback, but the JSON populated the expected values.
The terminal diagnostic now accepts a 16-bit seed, places it in
the shader operand and reports the four values measured from the
DMA buffer plus the actual completed fence sequence.

Testing exposed a teardown regression in kernel/core/virtio_gpu1413.inc.
The compute command created buffer ID 1 but did not record it in the
slot used by the shared unref path. VirGL rejected the unref of ID 0
with response 0x1203. Commit adeceab1 records the actual resource ID.

Build adeceab1 as stage13gpuword. After native1.py --stage 13
--image-revision stage13gpuword --profile compact, run
virgl1413_native.py --image-revision stage13gpuword --seed 53968
and repeat with --seed 65535. Both measured outputs matched the
independently calculated values, each completed five fences, and
the virtual profile without VirGL declined the command.
Both profiles retained zero DMA or mapping pages. App-submitted
Windows compute and physical GPUs still require separate acceptance.
M14 roadmap progress is 10 of 17 (59%).

[Before-fix teardown](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13gpuword-teardown-before.log)
[Installed compact baseline](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13gpuword-compact.json)
[Seed 53968](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13gpuword-seed53968.json)
[Seed 65535](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13gpuword-seed65535.json)

### Round 148 - same-media VirGL lifecycle and WGL presentation

The stage13gpuword ISO from adeceab1 passed the two-owner VirGL
observer, WGL presentation, and the VMware installation and original
7-Zip window regression. All reports have the same build ID and ISO
digest as the seeded compute test.

The two original MSI installations owned separate test services and
two live GPU contexts. The Notepad++ test service kept its process ID
and GPU handle during the 7-Zip removal and reinstall. It verified
pixels before stopping and after reboot. No GPU contexts were
retained. A separate WGL test completed 12 swaps, observed 87162
matching compositor pixels, and retained zero app pages. The GPU
callers are test fixtures using the app ownership and Windows API
paths. Physical GPU qualification and unmodified Windows GPU
callers remain open.

Reproduce with private_services1412_native.py --gpu --image-revision
stage13gpuword --remove-active-gpu-service --reinstall-with-live-gpu-peer
and file_control1413_native.py --image-revision stage13gpuword --gpu
--wgl after the compact baseline. Test the identical ISO in VMware
with vmware_starter14.py and vmware4.py --stage 13 --image-revision
stage13gpuword. M14 roadmap progress is 10 of 17 (59%).

[Two-owner VirGL lifecycle](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13gpuword-virgl-lifecycle.json)
[WGL presentation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13gpuword-wgl.json)
[VMware and original 7-Zip](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13gpuword-vmware.json)

### Round 149 - original Microsoft graphics caller rejected before entry

The Windows host's x64 Bubbles.scr is a Direct3D 9 application with a
direct import of d3d9.dll!Direct3DCreate9. tools/m14/inventory.py
identified this dependency from the original PE. The byte-identical
file was copied as Bubbles.exe for the existing app picker and its
installed bytes were checked. On the exact stage13gpuword ISO the
guest mapped the original image, reported unresolved imports and
exited before application entry. The capped runtime list starts
with EventActivityIdControl, CreateMutexExW and
WaitForThreadpoolTimerCallbacks. It must not be used as a full
dependency inventory. The Windows host did not launch the screensaver.

Reproduce with original_sqldiff_audit.py --revision stage13gpuword
--startup-exe <Windows System32 path to Bubbles.scr>
--expect-import-refusal. This mode checks the guest trace and keeps
the compatibility passed field false even when the expected refusal
is observed. The existing Windows comparison mode was retested with
the ANSI directory probe and passed on both systems.

Classification: partial Windows graphics compatibility, high severity
if the WGL fixture is presented as proof of general GPU app support.
A functional Direct3D device and rendering path are still required
for this caller. M14 roadmap progress remains 10 of 17 (59%).

[Original binary load result](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13gpuword-original-bubbles-refusal.json)

### Round 150 - rectangle operations exercised by a native caller

SetRect and UnionRect now implement signed rectangle operations in
user/windows8/window-api144.inc and export through user32. Invalid
user pointers are rejected. The x64 probe tests 64 generated pairs,
empty and inverted rectangles, destination aliasing, and the signed
coordinate extremes. The same probe passed on Windows and Engacer.
The old stage13gpuword image rejected both imports.

Build a0e50624 as stage13rectapi and prepare the compact baseline.
Compile tests/m14/rect_api_probe.c as a freestanding AMD64 Win32 console
PE with entry and its declared user32 and kernel32 imports. Run
original_sqldiff_audit.py --revision stage13rectapi --startup-exe
rect-api-probe.exe --startup-text M14_RECT_API_PASS. Repeat with
Bubbles.scr and --expect-import-refusal. The Microsoft executable
still stops before entry, although these two symbols disappear from
the error list. Classification: genuine rectangle APIs and partial
graphics application compatibility. M14 roadmap progress is
10 of 17 (59%).

[Win32 UnionRect contract](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-unionrect)
[Before-fix probe](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13gpuword-rect-api-before.json)
[Windows and Engacer results](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13rectapi-probe.json)
[Original Bubbles on the new image](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13rectapi-bubbles-refusal.json)

### Round 151 - live physical display mode through Win32

EnumDisplaySettingsW now obtains the physical framebuffer dimensions
from the same native display state used by the compositor. It reports
the active 32-bit primary mode using the Win64 DEVMODEW layout. The
supported queries are the current primary display and index zero.
Refresh rate, alternate modes and named devices remain unsupported.

Build 1f787926 as stage13display and install the compact QEMU baseline.
Compile tests/m14/display_mode_probe.c as a freestanding AMD64 Win32
console PE with entry and its declared user32 and kernel32 imports.
Run original_sqldiff_audit.py --revision stage13display --startup-exe
display-mode-probe.exe --startup-text M14_DISPLAY_MODE_PASS. The same
probe measured 1920x1080x32 on Windows and 1280x800x32 in Engacer,
matching the installed QEMU framebuffer. The original Bubbles SCR
no longer reports EnumDisplaySettingsW as missing but still stops
before entry at unrelated imports.

Classification: genuine active framebuffer mode query, partial
display enumeration and application compatibility. M14 roadmap
progress is 10 of 17 (59%).

[Win32 display mode contract](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-enumdisplaysettingsw)
[Installed framebuffer baseline](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13display-compact.json)
[Windows and Engacer measurements](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13display-mode-probe.json)
[Original Bubbles on the new image](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13display-bubbles-refusal.json)

### Round 152 - extended mutex handles backed by kernel ownership

CreateMutexExW uses the existing named-object, initial-owner and
scheduler wait paths. It grants the requested access mask and validates
the supported security attributes. Custom security descriptors still
return an explicit refusal. The new guest probe tested initial ownership,
a same-name alias reporting ERROR_ALREADY_EXISTS, rejection when waiting
on an alias without SYNCHRONIZE, and a second thread acquiring the mutex
only after the owning thread releases it. The same probe passed on
Windows. Cross-process inheritance through this new entry point has
not been independently exercised.

Build 10191913 as stage13mutexex and install the compact QEMU baseline.
Compile tests/m14/mutex_ex_probe.c as a freestanding AMD64 Win32 console
PE with entry and its declared kernel32 imports. Run
original_sqldiff_audit.py --revision stage13mutexex --startup-exe
mutex-ex-probe.exe --startup-text M14_MUTEX_EX_PASS. Repeat with
Bubbles.scr and --expect-import-refusal. The original executable no
longer reports CreateMutexExW as missing but still stops before entry.

Classification: genuine mutex operations in the tested profile,
partial application compatibility. M14 roadmap progress is
10 of 17 (59%).

[Win32 mutex contract](https://learn.microsoft.com/en-us/windows/win32/api/synchapi/nf-synchapi-createmutexexw)
[Windows and Engacer mutex test](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13mutexex-probe.json)
[Original Bubbles recheck](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13mutexex-bubbles-refusal.json)

### Round 153 - signed M14.13 loader rejects modified payload copies

The exact signed stage13poolsec USB from round 145 was checked against
its recorded SHA-256. Two disposable copies each had one byte changed.
The kernel copy changed the final byte of the unique KERNEL.ELF file
at USB byte offset 22325167. The init copy changed the byte at offset
22325260, inside the aligned INIT.BIN file immediately after the kernel.
The signed EFI executable was identical in both copies.

Use the same pinned QEMU secure firmware, SMM, and a fresh copy of the
enrolled variable store per run. Attach each raw USB via xHCI. Both
cases report SecureBoot=1 and SetupMode=0, then fail explicitly at
payload SHA256 verification and exit with 69 before setup starts.
The original USB hash was verified again after the test.

Classification: genuine signed-loader payload enforcement on the
owner-enrolled virtual profile. Factory OEM trust, physical Dell boot
and release acceptance remain open. M14 roadmap progress is
10 of 17 (59%).

[Exact tamper offsets, digests and firmware observations](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13poolsec-tamper-rejection.json)

### Round 154 - installed Secure Boot payload enforcement

The installed disk from round 145 was tested without USB or optical
media in the same disposable owner-enrolled OVMF profile. The test
used three independently created QCOW2 overlays over the same raw
installed SATA disk. The unchanged overlay reached the desktop for
the expected build ID. In one of the other overlays, a single byte
in the installed kernel was changed. In the other, a single byte
in the installed INIT.BIN was changed. Both returned exit 69 with
the payload SHA256 refusal before desktop startup. All three
reported SecureBoot=1 and SetupMode=0. The installed source disk's
full SHA-256 was unchanged after the experiment.

Reproduce by using the owned_fixture from round 145, locating the
unique installed kernel bytes in the EFI partition and the aligned
INIT.BIN after it, and patching only the reported offsets in
separate overlays. Boot each using copies of the enrolled vars
from the installation with ordinary UEFI disk discovery.

Classification: genuine installed-loader payload enforcement in the
tested virtual trust profile. Physical boot and factory trust remain
open. M14 roadmap progress is 10 of 17 (59%).

[Installed-disk exact offsets and outcomes](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13poolsec-installed-tamper-rejection.json)

### Round 155 - UEFI graphics diagnostics before kernel entry

Build 5e70ac89 as stage13gopdiag with
distros/engacer-desktop-m14-stage13.json. Run tests/m14/native1.py
with --stage 13 --image-revision stage13gopdiag --profile compact
under Python optimization. The 128 MiB QEMU profile installed the ISO
and booted twice from disk without installer media.

Boot the same ISO using tools/vm with UEFI, 512 MiB RAM and the
additional QEMU arguments -vga none. Serial reported that UEFI graphics
output was unavailable, followed by ELF_LOADED, EXIT_BOOT_SERVICES_OK
and the kernel entry marker identifying the same build. Normal QEMU
graphics and the no-VGA branch were tested. The firmware console warning
and the other rejection branches lack independent runtime evidence.
Framebuffers crossing 4 GiB remain unsupported. The Dell black screen
and its firmware path remain unverified.

Classification: genuine loader diagnostic and kernel entry without a VGA
device on the tested profile. M14 roadmap progress is 10 of 17 (59%).
Full audit signoff remains 0 of 8 areas.

[Installed QEMU baseline](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13gopdiag-compact.json)
[No-VGA marker sequence](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13gopdiag-absent.json)

### Round 156 - VMware recheck of the same UEFI diagnostic build

Package stage13gopdiag with tools/release/vmware_starter14.py
and run tests/m14/vmware4.py, both under Python optimization with
--stage 13 --image-revision stage13gopdiag. The test hashes the ISO
inside the starter archive. Its SHA-256 and build ID match the ISO
used in round 155. VMware UEFI with Secure Boot off installed from
a blank disk and completed two independent boots with the ISO
disconnected. The original 7-Zip file-manager window opened, moved
and closed after MSI installation. This VMware run checks the pinned
MSI identity and window behavior. It does not hash the installed EXE
or establish complete GUI compatibility.

Classification: genuine installed VMware execution in the declared
profile. Physical Dell boot, exact final media and full driver and
application acceptance remain open. M14 roadmap progress is 10 of 17
(59%). Full audit signoff remains 0 of 8 areas.

[Exact-media VMware report](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13gopdiag-vmware.json)

### Round 157 - verify VMware file-manager movement from captured pixels

The previous tests/m14/vmware4.py original_window_tasks reported a
window move based on sending mouse input and saving screenshots, with
no assertion on the resulting frame. A successful job exit alone
does not measure movement. Severity: medium, test evidence gap.

The test now compares the original window interior with the region
translated 40 pixels right and 30 down, the stationary region and
the before-launch and after-close frames. Rerun tests/m14/vmware4.py
with Python optimization, --stage 13 and --image-revision
stage13gopdiag against the same VMware starter as round 156. The
fresh install and disk boots passed. Translated pixel agreement was
99.97 percent; agreement at the original position was 73.86 percent.

In separate temporary copies of the four captures, replace the
open frame with the pre-launch image, the moved frame with the
original position, or the closed frame with the moved image. Each
case fails the corresponding verification under Python optimization.
These mutations validate the frame verifier, not the original
program's complete GUI or the installed executable's identity.

Classification: prior movement evidence was insufficient; visible
launch, movement and close are now independently measured on the
recorded VMware profile. Round checks complete: 5 of 5. Whole-audit
signoff remains 0 of 8 areas. M14.13 remains in development.

[Fresh VMware report](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13gopdiag-vmware-frames.json)
[Deliberately missing window actions](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13gopdiag-vmware-frame-negative.json)

### Round 158 - original file manager on the installed VMware disk

Round 157 tied the window actions to a pinned MSI but did not check
its installed executable on the VMware disk. The VMware acceptance
suite now checks that file after the guest is stopped following both
disk-only boots. It converts the owned VMDK to a temporary sparse raw
image, uses the independent volume reader to read 7zFM.exe, and
compares its SHA-256 with the recorded original MSI payload.
The comparison runs under Python optimization.

Invoke verify_original_file_manager from tests/m14/vmware4.py on the
stopped same-vm/EngacerOS.vmdk produced by round 157. The volume
reader returned 1,001,472 bytes and the exact expected digest.
Hashing the source VMDK before and after readback produced the same
digest. This round exercised the new readback against the existing
owned guest disk. A fresh end-to-end rerun with readback incorporated
remains open.

Classification: genuine installed original file identity and
previously verified visible window behavior in the named VMware
profile. The direct readback check passed (1/1). Whole-audit signoff
remains 0 of 8 areas and M14.13 remains open.

[Independent VMware disk readback](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13gopdiag-vmware-readback.json)

### Round 159 - integrated original-code VMware verification

Run the round 158 test code (bee0c5c9) under Python optimization,
using tests/m14/vmware4.py --stage 13 --image-revision stage13gopdiag.
The same ISO used in round 155 passed the blank-disk installation,
two independent disk-only boots, the three visible file-manager
actions and the cold readback of the exact 7zFM.exe on that disk.
The SHA-256 of the installed executable matches the original MSI
payload and the visible translation retained 99.97 percent of
the measured pixels at the expected offset.

Classification: genuine original-file identity and visible use
in this VMware UEFI development profile. Integrated rerun passed
(1/1). Whole-audit signoff remains 0 of 8 areas and M14.13 remains
open. Other callers, privileged drivers and physical hardware
require their own evidence.

[Integrated VMware report](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13gopdiag-vmware-verified.json)

### Round 160 - Windows COM API set routing and apartment lifetime

The original Bubbles.exe loader trace showed unresolved
CoInitializeEx and CoUninitialize imports under the COM API set.
Windows LoadLibraryW resolved that contract to combase.dll, with
identical GetProcAddress results for both exports. Engacer now
routes that contract to its existing COM provider.

Build 9f7b9b0f as stage13comset with the desktop stage 13 distro
and install the compact QEMU baseline. Compile
tests/m14/com_api_set_probe.c as a freestanding AMD64 Win32 console
PE with entry and no default libraries. Link the two COM imports
from api-ms-win-core-com-l1-1-0.dll and the other three from
kernel32.dll. Run original_sqldiff_audit.py under Python optimization
with --revision stage13comset --startup-exe com-api-set-probe.exe
--startup-text M14_COM_API_SET_PASS. Both systems returned success,
retained the initial COM mode after one of two uninitializations,
and accepted the other mode after the final uninitialization.
The initial probe had no base relocations and failed before entry
on Engacer. The verified build of the probe retains a real relocation.
The startup verifier now requires exit zero on Windows as well.

Repeat on the original Bubbles.scr with --expect-import-refusal.
The two COM imports are no longer among the missing imports.
Bubbles still stops before entry on other imports. No rendering
was observed.

Classification: genuine COM routing and apartment lifetime in
this profile, partial application compatibility. Installed build,
differential probe and original-binary refusal checks completed
(3/3). Whole-audit signoff remains 0 of 8 areas. M14.13 remains open.

[Compact QEMU report](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13comset-compact.json)
[Windows and Engacer COM probe](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13comset-probe.json)
[Initial fixed-base probe refusal](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13comset-fixed-probe-refusal.json)
[Original Bubbles refusal](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13comset-bubbles-refusal.json)

### Round 161 - Windows registry and PE resource API set routing

Build efa2089c as stage13coresets and install the compact QEMU
baseline. Windows maps the registry l1-1-0 and libraryloader l1-2-1
contracts to KernelBase. Engacer routes them to its existing Advapi32
registry and Kernel32 resource implementations.

Compile tests/m14/core_api_sets_probe.c as a freestanding AMD64
Win32 console PE with entry. Import FindResourceW, LoadResource,
LockResource and SizeofResource via the libraryloader contract.
Import RegCreateKeyExW, RegSetValueExW, RegQueryValueExW and
RegCloseKey via the registry contract. RegDeleteKeyW uses Advapi32
because the Windows registry contract does not expose it. Use
llvm-rc with LANGUAGE 9, 1 and 101 RCDATA {0x4ab3, 0xc951}.
Run original_sqldiff_audit.py under Python optimization with
--revision stage13coresets --startup-exe core-api-sets-probe.exe
--startup-text M14_CORE_API_SETS_PASS.

Both systems rejected the missing resource ID and verified the
embedded bytes, registry value readback and key deletion. Repeat
with the byte-identical Bubbles.scr and --expect-import-refusal.
Its RegCreateKeyExW and FindResourceW imports are no longer listed
as missing. That executable still stops at other imports, including
an older libraryloader contract. The provider aliases do not model
all Windows API-set export boundaries.

Classification: genuine registry and resource operations in the
tested profile, partial original application compatibility.
Completed this round: 3 of 3 checks. Whole-audit signoff remains
0 of 8 areas and M14.13 remains open.

[Compact QEMU report](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13coresets-compact.json)
[Windows and Engacer registry/resource probe](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13coresets-probe.json)
[Original Bubbles refusal](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13coresets-bubbles-refusal.json)

### Round 162 - distinguish the diagnostic limit from renderer support

The native import binder in user/windows8/loader141.inc stops at
its 24th unresolved normal import. The fixed-length lists in earlier
Bubbles audit reports cannot be used to count remaining imports.
Commit 4dc9e659 adds an explicit cap notice and maps the older
libraryloader l1-2-0 alias. Windows resolves that alias to KernelBase
and returns addresses for LockResource and SizeofResource.

Run llvm-readobj --coff-imports on the original Bubbles.scr, whose
sha256 is recorded alongside the inventory. It lists a static
d3d9.dll dependency and Direct3DCreate9. There is no Direct3D9
provider in the Engacer runtime. The existing GPU ABI provides
surface allocation, resize, fill, readback and presentation via the
native compositor. The VirGL compute self-test directly submits its
own shader and buffers from kernel code. Neither path establishes a
Direct3D9 device, draw call or application-provided shader interface.

Classification: genuine bounded loader refusal, misleading if the
reported list is read as complete, and an unimplemented original
renderer dependency. Static import inventory and Windows alias
verification are complete. Runtime cap notice and older alias
integration remain under test in stage13importcap. Whole-audit
signoff remains 0 of 8 areas and M14.13 remains open.

[Original binary import inventory](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/bubbles-windows-import-inventory.json)

### Round 163 - validate image revision names before compiling

The stage13importcap build compiled and then failed in media.package:
the 16-character revision passed m6's input check but exceeded
the 15-character suffix limit of M14 media. Reproduced by calling
m6.build with that revision and m14=True. Severity: low, build
workflow rejects a bad label too late.

Commit f8f8d18c shares the packaging validation with the start of
m6.build. Under Python optimization, replace m6.main with a callback
that fails if invoked, then call m6.build with the bad label.
It raises ValueError before invoking the callback. M14 with 15
suffix characters and M6 with 16 both pass the shared validator.

Classification: genuine early validation. Host checks completed
(3/3). The QEMU import diagnostic check was restarted under the
valid revision stage13impcap using the same loader source.
M14.13 remains open. Whole-audit signoff remains 0 of 8 areas.

### Round 164 - installed loader exposes the import diagnostic cap

Build 4dc9e659 as stage13impcap and install using native1.py
--stage 13 --image-revision stage13impcap --profile compact.
The QEMU install and two independent disk-only boots passed.
Run original_sqldiff_audit.py under Python optimization with
--revision stage13impcap --startup-exe Bubbles.scr
--expect-import-refusal. The original binary retains its recorded
SHA-256. It no longer lists LockResource or SizeofResource from
libraryloader l1-2-0. The guest now lists d3d9.dll!Direct3DCreate9
as unresolved and explicitly declares that its list stopped at 24.
The job exited with failure before original image entry.

Classification: genuine bounded loader diagnostics and confirmed
Direct3D9 import rejection. Installed and original-image diagnostic
checks completed (2/2). Whole-audit signoff remains 0 of 8 areas
and M14.13 remains open.

[Compact QEMU report](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13impcap-compact.json)
[Original Bubbles refusal and cap marker](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13impcap-bubbles-refusal.json)

### Round 165 - timer callback completion waits use real events

Build eca6a8ea as stage13timer, install with native1.py --stage 13
--image-revision stage13timer --profile compact and verify two
disk-only boots. Compile tests/m14/timer_wait_probe.c as a freestanding
AMD64 Win32 console PE with entry and its declared Kernel32 imports.
Run original_sqldiff_audit.py under Python optimization with
--revision stage13timer --startup-exe timer-wait-probe.exe
--startup-text M14_TIMER_WAIT_PASS.

Windows and the installed QEMU guest both exercised two waiters
against a callback held on a separate event. The timer was disarmed.
Neither waiter could finish before the held callback was released.
Both then returned only after callback completion. A Windows test
variant omitting the wait in wait_callback exited with 5 at the
premature-return check.

Engacer uses one worker per timer and dispatches directly. It has no
pending callback queue to cancel. This evidence covers calls with
both cancel flags against an active callback. It does not cover
Windows-style overlapping periodic callbacks or callback environments.
Bubbles no longer reports the missing wait entry point, but is still
refused before entry, including on Direct3DCreate9.

Classification: genuine active-callback synchronization, partial
Windows threadpool behavior. Four checks completed (4/4): compact
installation, Windows/Engacer differential, Windows negative control
and Bubbles import recheck. Whole-audit signoff remains 0 of 8 areas
and M14.13 remains open.

[Compact QEMU report](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13timer-compact.json)
[Windows and Engacer timer wait](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13timer-probe.json)
[Original Bubbles refusal](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13timer-bubbles-refusal.json)

### Round 166 - Windows multimedia and CRT clocks

Build 23bcc60c as stage13clocks and install with native1.py
--stage 13 --image-revision stage13clocks --profile compact.
Compile tests/m14/windows_clocks_probe.c as a freestanding AMD64
Win32 console PE with entry. Import timeGetTime from WinMM,
time and _time64 from MSVCRT, and the remaining functions from
Kernel32. Run original_sqldiff_audit.py under Python optimization
with --revision stage13clocks --startup-exe windows-clocks-probe.exe
--startup-text M14_WINDOWS_CLOCKS_PASS.

The same binary passed on Windows and the installed QEMU guest.
It measured 165 ms and 150 ms respectively around Sleep(150).
The guest UTC value 1796559384 fell between the Windows reference
sample 1796559306 and host report time. CRT storage and return
values agreed with the respective FILETIME readings. Kernel review
traces UTC to the RTC plus elapsed microseconds and uptime to the
scheduler clock. WinMM period control and wraparound runtime
testing are outside this run.

Recheck the original Bubbles.scr using --expect-import-refusal.
The two original clock imports are no longer unresolved. Bubbles
still fails before entry, including on the missing Direct3D9
factory. It reported 22 unresolved entries on this build.

Classification: genuine clock integration for the verified static
imports, partial application compatibility. Installed build,
differential clock probe and original application recheck passed
(3/3 scoped checks). Whole-audit signoff remains 0 of 8 areas
and M14.13 remains open.

[Compact QEMU report](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13clocks-compact.json)
[Windows and Engacer clock readings](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13clocks-probe.json)
[Original Bubbles refusal](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13clocks-bubbles-refusal.json)

### Round 167 - checked CRT memory operations and thread-local errno

Build a66845a4 as stage13crtmem and install with native1.py
--stage 13 --image-revision stage13crtmem --profile compact.
Compile tests/m14/crt_memory_probe.c as a freestanding AMD64 Win32
console PE with entry and no default libraries. Import memcpy_s,
memmove_s and _errno from MSVCRT, and the rest from Kernel32.
Run original_sqldiff_audit.py under Python optimization with
--revision stage13crtmem --startup-exe crt-memory-probe.exe
--startup-text M14_CRT_MEMORY_PASS.

The same binary passed on Windows and installed QEMU. The probe
checks exact output over 64 seeded inputs, forward and backward
overlap, zero-length behavior, NULL source, undersized destination
and errno isolation across two threads. The Windows negative variant
substitutes success without copying at the first memcpy_s call.
It exits with 2 at the destination-byte check.

The byte-identical Bubbles recheck no longer lists either memory
import as unresolved. It still stops before entry, with 20 unresolved
imports including Direct3DCreate9. This round covers legacy MSVCRT
behavior observed on the reference Windows host and does not qualify
UCRT invalid-parameter dispatch.

Classification: genuine bounded copy and move operations with
thread-local errno. Four scoped checks completed (4/4).
Whole-audit signoff remains 0 of 8 areas. M14.13 remains open.

[Compact QEMU report](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13crtmem-compact.json)
[Windows and Engacer memory probe](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13crtmem-probe.json)
[Success-without-copying negative control](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13crtmem-negative.json)
[Original Bubbles refusal](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13crtmem-bubbles-refusal.json)

### Round 168 - legacy CRT sort, conversion and scalar arithmetic

Build 06256c2e as stage13numbers and install with native1.py
--stage 13 --image-revision stage13numbers --profile compact.
Compile tests/m14/crt_numbers_probe.c as a freestanding AMD64 Win32
console PE with entry and no default libraries. Import _atoi64,
qsort, _errno, _finite and sqrtf from MSVCRT and the remaining
functions from Kernel32. Run original_sqldiff_audit.py under Python
optimization with --revision stage13numbers --startup-exe
crt-numbers-probe.exe --startup-text M14_CRT_NUMBERS_PASS.

The same binary passed on Windows and installed QEMU. It verified
all 97 records in both sort orders, including duplicate keys and
record integrity. It checked decimal overflow and errno, finite
classification, 127 integer roots, signed zero and the error for a
negative radicand. The Windows negative variant omits the qsort call
and exits with 3 at the first ordering error. Floating-point status
flags and locale-specific numeric parsing were outside this probe.

The byte-identical Bubbles recheck no longer lists these four
imports. It still stops before entry, with 16 unresolved imports
including Direct3DCreate9. Classification: genuine generic CRT
operations in the tested profile, partial original app compatibility.
Four scoped checks completed (4/4). Whole-audit signoff remains
0 of 8 areas and M14.13 remains open.

[Compact QEMU report](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13numbers-compact.json)
[Windows and Engacer numeric probe](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13numbers-probe.json)
[Missing-sort negative control](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13numbers-negative.json)
[Original Bubbles refusal](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13numbers-bubbles-refusal.json)

### Round 169 - thread-local Windows activity identifiers

Build ee19c03e as stage13activity and install with native1.py
--stage 13 --image-revision stage13activity --profile compact.
Compile tests/m14/activity_id_probe.c as a freestanding AMD64 Win32
console PE with entry and no default libraries. Import
EventActivityIdControl from Advapi32 and the remaining functions
from Kernel32. Run original_sqldiff_audit.py under Python optimization
with --revision stage13activity --startup-exe activity-id-probe.exe
--startup-text M14_ACTIVITY_ID_PASS.

The same binary passed on Windows and installed QEMU. It checked
the five control modes, 128 distinct generated identifiers, empty
initial state of new threads, unchanged parent state and rejection
of an invalid control code. The Windows negative variant omits the
first SET_ID call and exits with 5 at the parent readback.

The generated identifier reserves a kernel process ID and a
per-process atomic sequence. These observations exercise activity
ID state, not an ETW event transport or cross-process runtime
uniqueness. Bubbles no longer reports EventActivityIdControl as
missing. It still stops before entry with 15 unresolved imports,
including Direct3DCreate9.

Classification: genuine thread-local ID control, partial original
application compatibility. Four scoped checks completed (4/4).
Whole-audit signoff remains 0 of 8 areas and M14.13 remains open.

[Compact QEMU report](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13activity-compact.json)
[Windows and Engacer activity probe](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13activity-probe.json)
[Missing SET_ID negative control](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13activity-negative.json)
[Original Bubbles refusal](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13activity-bubbles-refusal.json)

### Round 170 - initialize VirGL resize targets before committing dimensions

Previously, user/windows8/wgl1413.inc committed the new dimensions
before attempting a separate GPU clear. A transient failure of that
clear could leave the runtime reporting a successful subsequent resize
at the same dimensions without repeating initialization. Severity:
medium, inconsistent state after a failed device operation.

Commit a3ffc21b performs the clear in the kernel resize sequence,
after binding the new target and before releasing the old target
or exposing new dimensions. The kernel reports failure if any of
those operations fail. Device-command failure can still reset the
shared device, as documented by the kernel's existing recovery path.

Build a3ffc21b as stage13gpurz and run native1.py --stage 13
--image-revision stage13gpurz --profile compact under Python
optimization. Run file_control1413_native.py --gpu --wgl
--image-revision stage13gpurz on the installed image. The updated
fixture reads the far corner immediately after both size changes,
before application drawing, and requires zero. It then verifies
clear colors, the second context's retained output and real
presentation. The compositor capture had 87,162 matching pixels
and the guest reported zero retained pages after teardown.

Classification: genuine native VirGL resize and presentation on
the tested QEMU profile. Installed and graphics regression checks
completed (2/2). No backend fault was injected in this run.
Whole-audit signoff remains 0 of 8 areas and M14.13 remains open.

[Compact QEMU report](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13gpurz-compact.json)
[Installed WGL resize and presentation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13gpurz-wgl.json)

### Round 171 - GPU resize test rejects a corrupted initial pixel

In a detached test checkout of a3ffc21b, change the color passed to
gpu1413_clear inside gpu1413_resize_owned from 0 to 0xff3388ccu.
Commit only that mutation. Building from uncommitted modified bytes
was rejected by the source integrity check. Build the committed
variant as stage13gpubad. As in round 170, run native1.py with
--stage 13 --image-revision stage13gpubad --profile compact and
file_control1413_native.py --gpu --wgl --image-revision stage13gpubad
under Python optimization.

The modified ISO installed and booted twice from disk. The WGL
fixture exited with 106 at its initial-pixel readback check and both
M142_ROOT_EXIT and M8_JOB_FAILED recorded 0x6a. The harness failed
with exit 1. This distinguishes a bad GPU result from a failed boot
or a test that accepts any successful graphics call. Restore the
detached checkout to the base commit after the run.

Classification: genuine negative control for the pixel oracle,
with runtime behavior reproducible from the recorded one-line
mutation. Two scoped checks completed (2/2). Shared-device reset
and recovery after transport faults are still unverified in this
round. Whole-audit signoff remains 0 of 8 areas and M14.13 remains
open.

[Modified image install and disk boot](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13gpubad-compact.json)
[Exact mutation and intended guest failure](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13gpubad-negative.json)

### Round 172 - WGL recovery after loss of the native GPU context

Before 58bf6171, deleting a WGL context kept its runtime slot
occupied when the native handle was already gone. Severity:
medium, the process can lose the ability to recreate contexts
while the owning thread continues to run.

Build 58bf6171 as stage13gpulos and install with native1.py
--stage 13 --image-revision stage13gpulos --profile compact.
Run file_control1413_native.py --gpu --wgl --image-revision
stage13gpulos under Python optimization. The probe deletes the
last kernel GPU context via the native GPU API, which takes the
kernel device-close path. It then deletes the stale WGL object,
checks that it cannot be rebound, opens two new contexts and
reads back the expected color. Presentation and both resize
checks still pass. The run reports zero retained pages.

Run the same updated probe against the earlier stage13gpurz ISO.
It fails with guest code 89 at the stale-context cleanup check.
The manipulated lifetime is an explicit native delete by the
owning fixture. There was no GPU command timeout or disconnect.

Classification: genuine recovery from a missing native object in
the tested profile. Three scoped checks completed (3/3).
Transport fault recovery, original renderer compatibility and
physical GPU qualification remain open. Whole-audit signoff
remains 0 of 8 areas and M14.13 remains open.

[Compact QEMU report](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13gpulos-compact.json)
[WGL recovery and real pixel readback](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13gpulos-wgl.json)
[Regression reproduced on the earlier ISO](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13gpulos-old-image-negative.json)

### Round 173 - identify the original renderer ordinal import

The Bubbles refusal reports COMCTL32.dll ordinal 344. Inspect
the application manifest in the pinned Bubbles.scr and run
llvm-readobj --coff-exports on the native x64 provider files.
Bubbles requests Microsoft.Windows.Common-Controls 6.0.0.0.
The two inspected WinSxS version 6 copies export TaskDialog
at ordinal 344. The System32 copy has no address at that ordinal.
The native Engacer runtime does not export TaskDialog.

Classification: confirmed missing original-renderer dependency.
Manifest and provider checks completed (2/2). Implementation
and runtime verification remain open. Whole-audit signoff remains
0 of 8 areas and M14.13 remains open.

[Manifest identity and ordinal inventory](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/bubbles-comctl32-ordinal.json)

### Round 174 - actual VirtIO GPU error response and app recovery

In an isolated checkout of 58bf6171, apply and commit the exact
reproduction_patch in stage13gpuerr-recovery.json. The patch
substitutes one unsupported VirtIO command for a clear with a
unique test color and extends the WGL fixture. The command still
passes through the normal DMA queue to the actual virtual device.
Build as stage13gpuerr and run native1.py --stage 13
--image-revision stage13gpuerr --profile compact followed by
file_control1413_native.py --gpu --wgl --image-revision
stage13gpuerr under Python optimization.

QEMU returned error response 0x1200 to request type zero.
Both contexts in the process lost their native objects and their
next use reported a GL error. The fixture deleted the old WGL
objects, recreated a native context, and read back 16 exact
pixels from a new clear. The ordinary presentation checks
then passed and the guest reported zero retained pages. The
readback_pixels field inherited from the ordinary fixture covers
the normal suite and does not include those extra 16 pixels.

Classification: genuine recovery from a virtual device command
rejection. Two scoped checks completed (2/2). Physical device
disconnect, command timeouts, preservation across a shared-device
reset and original renderer support remain open. Whole-audit
signoff remains 0 of 8 areas and M14.13 remains open.

[Modified ISO install and disk boot](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13gpuerr-compact.json)
[Real device error, recovery and exact test patch](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13gpuerr-recovery.json)

### Round 175 - native modal TaskDialog and real common-button selection

Build c228639b as stage13taskdlg and install with native1.py
--stage 13 --image-revision stage13taskdlg --profile compact.
Compile tests/m14/task_dialog_probe.c as a freestanding AMD64 Win32
console PE with entry. Import TaskDialog from COMCTL32 ordinal 344
using TaskDialog @344 NONAME, and embed a manifest requesting
Common-Controls 6.0.0.0 with public-key token 6595b64144ccf1df.
Run original_sqldiff_audit.py under Python optimization with
--revision stage13taskdlg --startup-exe task-dialog-probe.exe
--startup-text M14_TASK_DIALOG_PASS --startup-dialog-button
"Task dialog default" OK --startup-dialog-button "Task dialog Retry" Retry.

The first guest attempt timed out in the test helper while looking
for a Windows-style foreground button. The final run uses QEMU
pointer clicks on each visible, named guest button. Windows uses
the binary's owned test helper to select a native button. The same
binary passed in both systems and returned the expected ID for the
default OK and selected Retry buttons. Exact report includes both
guest pointer actions. Resource strings, icon variants, text
wrapping, cancellation and all combinations of common buttons
require further coverage. The runtime explicitly refuses stock icons.

The byte-identical Bubbles recheck no longer reports COMCTL32
ordinal 344. Fourteen imports remain unresolved, including
Direct3DCreate9. Classification: genuine native modal dialog for the
exercised cases, partial TaskDialog and app compatibility.
Three scoped checks completed (3/3). Whole-audit signoff remains
0 of 8 areas and M14.13 remains open.

[Compact QEMU report](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13taskdlg-compact.json)
[Initial guest automation failure](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13taskdlg-first-run.json)
[Windows and actual QEMU button selections](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13taskdlg-probe.json)
[Original Bubbles refusal](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13taskdlg-bubbles-refusal.json)

### Round 176 - CRT lock recursion and ANSI version layout

Build 672550f6 as stage13rtcore and install with native1.py
--stage 13 --image-revision stage13rtcore --profile compact.
Compile tests/m14/crt_lock_version_probe.c as a freestanding AMD64
Win32 console PE with entry and no default libraries. Import _lock
and _unlock from MSVCRT, GetVersionExA through the sysinfo l1-1-0
API set and the other functions from Kernel32. Run
original_sqldiff_audit.py under Python optimization with
--revision stage13rtcore --startup-exe crt-lock-version-probe.exe
--startup-text M14_CRT_LOCK_VERSION_PASS.

On Windows and installed QEMU a separate lock index stayed usable.
A worker blocked until the last of two recursive acquisitions was
released. The ANSI and Unicode APIs agreed within each OS, the
148-byte ANSI write preserved the extension bytes, and the 149-byte
structure was rejected. Engacer still exposes the established
Windows 6.1 application compatibility profile. The lock test covers
two of the runtime's private lock indices.

Rerun the round 175 button test with the expanded case containing
all six standard buttons. The default OK and Retry both return
the expected IDs on the new ISO after actual guest clicks. The
original Bubbles recheck reports 11 unresolved imports. The
three imports added this round are no longer listed. Bubbles
still stops before entry, including on Direct3DCreate9.

Classification: genuine native lock ownership and version-buffer
handling, partial application compatibility. Four scoped checks
completed (4/4). Whole-audit signoff remains 0 of 8 areas and
M14.13 remains open.

[Compact QEMU report](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13rtcore-compact.json)
[Windows and Engacer lock and version probe](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13rtcore-probe.json)
[TaskDialog regression](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13rtcore-dialog.json)
[Original Bubbles refusal](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13rtcore-bubbles-refusal.json)

### Round 177 - native float trigonometry and MSI memory regression

The Windows CRT now calls a pinned musl 1.2.5 math subset under
its native ABI. Verify source hashes using
third_party/musl-math/provenance.json. The freestanding port
compiles the unchanged upstream functions. The Win32 wrappers
retain the observed MSVCRT domain-error status.

The first integrated link exceeded the 1 MiB runtime limit.
Commit dca5eb01 moves the CFB FAT from static storage to a
sector-sized allocation after FAT geometry validation. A normal
close releases it. The linked PT_LOAD span is 926,760 bytes,
leaving 121,816 bytes under the unchanged limit. The five existing
msi_template1412_host.py checks passed. The broader
install147_host.py fixture currently fails to compile because
its host shim lacks declarations used by stream147.inc. The
installed QEMU probe successfully prepared an original 7-Zip
installation before executing the fixture.

Build dca5eb01 as stage13trig. Run native1.py --stage 13
--image-revision stage13trig --profile compact. Generate
windows_trig_vectors.inc with tests/m14/windows_trig_vectors.py
using Windows MSVCRT. Compile windows_trig_probe.c as a
freestanding AMD64 Win32 console PE with entry, include the
generated directory, and link sinf, cosf, acosf, atan2f and
_errno from MSVCRT and the remaining entry points from Kernel32.
Run original_sqldiff_audit.py under Python optimization with
--revision stage13trig --startup-exe windows-trig-probe.exe
--startup-text M14_TRIG_PASS.

The same binary passed on Windows and Engacer for 128 inputs
per function within 3 ULP, including maximum finite inputs,
subnormal inputs and signed zero. Four explicit domain errors
also matched. A Windows fixture variant returning zero for
sine fails at comparison with exit 1. The original Bubbles
binary reports seven unresolved imports, including Direct3DCreate9,
and still stops before entry.

Classification: genuine floating-point routines and on-demand
MSI allocation in the tested cases. The five scoped checks
passed. Broader MSI host test remains unavailable. Whole-audit
signoff remains 0 of 8 areas and M14.13 remains open.

[Compact QEMU report](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13trig-compact.json)
[Windows and Engacer float comparison](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13trig-probe.json)
[Constant sine negative control](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13trig-negative.json)
[Original Bubbles refusal](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13trig-bubbles-refusal.json)

### Round 178 - legacy CRT classes, allocation callbacks and fatal exit

Build a55f8a26 as stage13crtold and run native1.py --stage 13
--image-revision stage13crtold --profile compact. Commit 93b99dd5
contains tests/m14/legacy_crt_probe.c and the runtime comparison
harness. Compile that probe with clang --target=x86_64-pc-windows-msvc
-O2 -ffreestanding -fno-builtin -fno-stack-protector and link
with lld-link /nodefaultlib /timestamp:0 /subsystem:console /entry:entry,
using its declared MSVCRT and Kernel32 imports. For the fatal variant
also compile with -DCHECK_FATAL_CRT and link with /base:0x111000000 /fixed.
Run original_sqldiff_audit.py under Python optimization with
--revision stage13crtold --startup-exe legacy-crt-regular.exe
--startup-text M14_LEGACY_CRT_PASS. For the fatal variant use
--startup-exe legacy-crt-fatal.exe --startup-text R6008 --startup-exit 255.

The ordinary probe is an authored fixture run byte-identically on
Windows and installed Engacer. The reference checks cover all 65,536
wide code units and all 256 lead bytes for each of six code pages.
The probe also checks rejection of an unsupported code page without
changing the prior setting, callback registration and removal, and
callback return and argument handling with a 64-bit allocation size.
This proves character classification and explicit callback dispatch.
Allocator failure integration and code-page conversion are outside
this probe's coverage.

The byte-identical third-party Bubbles binary now reports three
unresolved imports, down from seven in round 177. It still stops
before entry on __CxxFrameHandler3, _vsnwprintf and Direct3DCreate9.
The refusal report records observed_import_refusal=true and
passed=false because the app itself did not run.

[Compact QEMU report](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13crtold-compact.json)
[Windows and Engacer CRT comparison](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13crtold-regular.json)
[Original Bubbles refusal](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13crtold-bubbles-refusal.json)

The fatal fixture exited with 255 and emitted the same R6008 diagnostic
on Windows and Engacer. This verifies stderr and termination on that
specific error path. GUI diagnostics and other error codes remain
unverified.

Classification: genuine implementations in the evaluated CRT paths,
partial C runtime and original application compatibility. All eight
scoped controls completed, including the expected Bubbles refusal.
Whole-audit signoff remains 0 of 8 areas and M14.13 remains open.

[Fatal CRT comparison](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13crtold-fatal.json)

### Round 179 - distinguish loader refusal from application failure

Run the optimized startup harness against Bubbles.scr on stage13crtold
with --expect-import-refusal. Repeat with a byte-identical copy of the
fatal CRT fixture, named legacy-crt-fatal-refusal-negative.exe, using
the same option. Bubbles was refused before dispatch at loader141.inc:929
and the verifier exited zero. The fatal fixture reached dispatch, returned
255 in the guest and the verifier rejected the refusal claim with exit 1.

The verifier now also requires a nonzero guest exit and absence of the
entry dispatch marker when classifying import refusal. The generic
startup report describes its input as caller-supplied, since this path
can accept either a third-party binary or an authored fixture.
Classification: genuine loader refusal and genuine post-dispatch failure
in the two observed cases. Both scoped checks completed. Whole-audit
signoff remains 0 of 8 areas and M14.13 remains open.

[Original Bubbles refusal](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13crtold-bubbles-refusal.json)
[Post-dispatch negative control](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13crtold-refusal-negative.json)

### Round 180 - independent Windows wide formatter reference

Run py -3.10 -O tests/m14/windows_wide_format_reference.py on native
Windows x64. The tool calls _vsnwprintf in System32/msvcrt.dll and
records the DLL hash, Windows x64 argument slots as typed inputs, return
values and complete UTF-16 buffer bytes. All 35 inputs preserve the
guard code unit. A second capture matches the first byte for byte.

For abc with capacity two, legacy MSVCRT writes two characters and
returns -1. At capacity three it writes all three and returns 3
without a terminator. At capacity four it also writes a terminator.
The reference covers UTF-16 precision, mixed wide and narrow strings,
legacy exponent spelling, pointer formatting, signed 64-bit minimum
and 24 seeded width, precision and integer combinations.

Classification: a verified Windows reference and an unimplemented
Engacer import. Both scoped reference controls completed. No native
Engacer formatting result is claimed. Whole-audit signoff remains
0 of 8 areas and M14.13 remains open.

[Windows runtime reference](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/windows-wide-format-reference.json)

### Round 181 - integer and text formatter core with host comparison

Compile tests/m14/windows_wide_format_host.c with clang
--target=x86_64-pc-windows-msvc -O2 -ffreestanding -fno-stack-protector.
Link the object with lld-link /dll /noentry /nodefaultlib and pass the
DLL to windows_wide_format_reference.py --integer-text-library under
optimized Python. The host adapter compiles the Engacer C source
directly. Its integer and text paths match the MSVCRT return value and
all UTF-16 output and guard bytes on 34 of the 34 relevant cases.
The floating-point reference case is outside this host comparison.

In a temporary copy, change the final success boundary from
sink.count<=capacity to sink.count<capacity and rebuild the adapter.
The same comparison exits 1 on abc at capacity three. Windows returns
3, and the mutated adapter returns -1 with otherwise identical bytes.

Classification: genuine, partial formatter core exercised on the
Windows host. The PE export remains unbound while the floating-point
and remaining locale and format semantics are incomplete. Both scoped
host controls completed. No native Engacer execution is claimed.
Whole-audit signoff remains 0 of 8 areas and M14.13 remains open.

### Round 182 - legacy floating-point formatter and PE export

Commit e53ea051 connects the formatter to x64 MSVCRT. It converts
binary64 to decimal using integer arithmetic, with explicit rounding,
legacy exponent spelling, signed zero, and separate hexadecimal and
non-finite paths. The selected text codec remains Windows-1252.
The formatter does not cover every legacy locale and conversion.
Unrecognized conversions return -1 instead of reporting success.

Rebuild the host adapter as in round 181. Run the optimized Windows
reference script with --formatter-library pointing to the DLL.
The return value and each output and guard byte match native MSVCRT
for all 123 cases, including minimum subnormal, largest finite,
signed zero, exact rounding cases and 32 generated binary64 values.

Compile windows_wide_format_probe.c with the Windows x64 target
and link to _vsnwprintf from MSVCRT and the three declared Kernel32
imports, using /nodefaultlib /subsystem:console /entry:entry. The
resulting x64 variadic probe passes on Windows. The stage13wide
QEMU build and installed comparison are pending at this checkpoint.
This establishes two host checks, with two guest checks pending.
Whole-audit signoff remains 0 of 8 areas and M14.13 remains open.

[Windows host comparison](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/windows-wide-format-host.json)

### Round 182 final guest results

Build e53ea051 as stage13wide with the M14.13 distro recipe. The
optimized compact QEMU run installed and booted twice without the ISO.
The first probe link was rejected at loader141.inc:758 because its fixed
base lay outside the supported range. Relink the fixture with
/base:0x111000000 /fixed, leaving the test source unchanged. Run the
optimized startup harness with --startup-text M14_WIDE_FORMAT_PASS.
Windows and installed Engacer both return zero and print the marker
with the same executable SHA-256. Run the same fixture on stage13crtold
with --expect-import-refusal. That older ISO rejects that exact PE
at its missing _vsnwprintf import, before application dispatch.

The original Bubbles binary now reports two missing imports,
__CxxFrameHandler3 and Direct3DCreate9. It still stops before entry.
The two originally pending guest controls and two added controls
(the compact install and old-media refusal) are verified. The
completed round has six of six scoped controls. Classification:
genuine native formatting for the exercised ABI and format cases,
partial overall Windows formatter and PE layout compatibility.
Whole-audit signoff remains 0 of 8 areas and M14.13 remains open.

[Compact QEMU report](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wide-compact.json)
[Initial fixed-base refusal](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wide-probe-fixed-base-refusal.json)
[Same fixture refused by the old ISO](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wide-old-import-refusal.json)
[Windows and installed Engacer passing result](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wide-probe.json)
[Original Bubbles refusal](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wide-bubbles-refusal.json)

### Round 183 - standard fixed PE32+ base and large VM coexistence

The first round 182 fixture was accepted by Windows and refused by
Engacer before import parsing at loader141.inc:758. Its ordinary
0x140000000 fixed base collided with the start of Engacer's large
VirtualAlloc region. Commit 3f06800c separates the upper page-table
branch boundary from the large-allocation start. M14 now reserves
[0x140000000, 0x148000000) for aligned fixed PE32+ images, and the space
above it still fits the full 384 MiB reservation. The loader still
requires a bounded reservation and applies image section permissions.

Build 3f06800c as stage13fixedpe. Run the compact installed QEMU test
and retry the exact previously refused probe without relinking it.
Separately compile windows_fixed_image_vm_probe.c as freestanding x64,
link with /nodefaultlib /timestamp:0 /subsystem:console /entry:entry
/base:0x140000000 /fixed and link its declarations from Kernel32.
The second probe verifies the image base, rejection of a VirtualAlloc
reservation on the loaded image, a 384 MiB reservation, two actual
writes at the edges and release. It passes on Windows. The clean M14
build and both installed guest tests are pending at this checkpoint.
Whole-audit signoff remains 0 of 8 areas and M14.13 remains open.

[Previous ISO rejection](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wide-probe-fixed-base-refusal.json)

The revision label stage13fixedpe already had development artifacts
from dfeb0c2b in the validation checkout. The first asynchronous VM
probe selected that older ISO and was refused at its preferred base.
That result does not exercise 3f06800c. The new watcher requires the
expected full manifest commit and a matching compact report build ID.

The startup harness now accepts --source-commit and checks it before
removing any previous report. As a negative control, run against
stage13wide with the full 3f06800c commit. The harness returns 1 for
the mismatch with the e53ea051 manifest and the prior Bubbles report
retains its SHA-256. This checks the wrong-source refusal even where
the old manifest, ISO and compact report agree with each other.

### Round 183 final guest results

The new compact ISO matches source 3f06800c and build
8492f20274957c020d469c4bd7b1dfab. It installs and starts twice
without installer media. The originally refused wide-format fixture
now runs byte-identically at its original fixed address and returns
zero with the same marker as Windows. The separate VM fixture also
returns zero. The guest refuses the overlapping reservation with
error 487, then reserves 384 MiB, commits and accesses the first and
last pages, and releases the region.

Classification: genuine bounded fixed-image mapping and real
reserve/commit/release with resident writes at the tested edges.
All five scoped controls completed, including the stale-source
negative control. These results cover the standard base and two
fixtures. Whole-audit signoff remains 0 of 8 areas and M14.13 is open.

[Compact installation and boot](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13fixedpe-current-compact.json)
[Previously refused PE at its original fixed address](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13fixedpe-default-address.json)
[Fixed image and 384 MiB reservation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13fixedpe-large-vm.json)

### Round 184 - legacy x64 C++ exception reference and native refusal

Compile windows_cxx_eh3_probe.cpp with clang++ --target=x86_64-pc-windows-msvc
-std=c++17 -O2 -fexceptions -fcxx-exceptions -fno-stack-protector.
Use lld-link /nodefaultlib /timestamp:0 /subsystem:console /entry:entry
/base:0x140000000 /fixed /opt:ref with MSVCRT imports __CxxFrameHandler3
and _CxxThrowException and the declared Kernel32 imports. The fixture
emits real compiler exception descriptors and funclets. Its freestanding
type descriptor vtable exits with 35 if unexpectedly invoked.

Windows selects the non-primary Right base of a thrown Payload, runs
both cleanup funclets in order, and rethrows to the outer typed catch.
The reference returns zero after observing the caught subobject, full
payload and destructor ordering. Changing the first catch's expected
cleanup order from 21 to 12 makes the Windows fixture exit 31.

Run the exact positive executable through the optimized startup
harness with --revision stage13fixedpe --source-commit
3f06800c6d772eb82ace8caae9744d5304d54dab --expect-import-refusal.
The guest maps the same bytes and rejects __CxxFrameHandler3 before
dispatch. The named _CxxThrowException import currently resolves to
guard_throw146, so its availability is also not execution evidence.
The frame handler implementation still needs real C++ type matching,
cleanup and catch transfer, including rethrow state.

Classification: genuine native Windows execution of the reference,
unimplemented Engacer EH3 behavior. Three scoped checks completed.
Whole-audit signoff remains 0 of 8 areas and M14.13 remains open.

[Windows positive and mutation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/windows-cxx-eh3-reference.json)
[Exact-byte Engacer refusal](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13fixedpe-cxx-eh3-refusal.json)

### Round 185 - compiler-produced EH3 metadata parser

Compile windows_cxx_eh3_table_host.c freestanding with clang targeting
x86_64-pc-windows-msvc at -O2 and link with lld-link /dll /noentry
/nodefaultlib. Run py -3.10 -O tests/m14/windows_cxx_eh3_table_host.py
with the round 184 PE and the linked host DLL. The adapter passes the
real compiler-produced exception directory and mapped sections to
cxx-eh3-table.h. The decoder recovers two try ranges and three catches
in the main function and one cleanup callback in the throwing function.
Each IP-to-state boundary returns the expected state on either side.

Eight independent in-memory metadata changes are rejected, covering
bad magic, unbounded state arrays, a cyclic cleanup state and
out-of-image IP entries in both tables. The original signed-off
Windows behavior and current guest refusal from round 184 are unchanged.

Classification: genuine bounded EH3 metadata decoding, partial
implementation of the overall C++ runtime. Both scoped parser controls
completed. The PE export and native callback execution are still absent.
Whole-audit signoff remains 0 of 8 areas and M14.13 remains open.

[Parser results](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/windows-cxx-eh3-table-host.json)

### Round 186 - EH3 thrown-type selection

Relink the round 184 fixture with /map:probe.map. The resulting PE
retains the same SHA-256. Build the host adapter from round 185 and
pass the link map with --link-map. The linker resolves the actual
throw info and type descriptors; the host passes independently mapped
copies to the matcher. The full Payload resolves at offset zero and
the secondary Right base resolves at offset four. Wildcard matching,
a different decorated name, const qualification in both directions
and an out-of-image throw table are checked separately.

The compiler-produced fixture and all eight parser mutation checks
still pass. The seven added type-matching checks all pass, including
the three mismatch or invalid-data controls. The parser and matcher
do not dispatch an exception yet. Applying the pointer adjustment,
copying catch objects, recording rethrow state and invoking cleanup
and catch funclets remain runtime work.

Classification: genuine bounded thrown-type decoding and selection
under the host adapter, partial EH3 implementation. Seven of seven
new scoped controls completed. Whole-audit signoff remains 0 of 8
areas and M14.13 remains open.

[Host type-matching result](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/windows-cxx-eh3-type-host.json)

### Round 187 - connect EH3 dispatch to the AMD64 runtime

Commit 4d0c0e46 binds the x64 CRT throw and EH3 frame-handler exports.
The throw thunk carries the PE caller's object and metadata into the
existing software exception path. The frame handler walks matching
try states, binds the catch object, invokes selected unwind funclets
and resumes at the continuation returned by the catch funclet.
A catch can propagate the same thrown object to a surrounding handler.

The M14 PE and Win32 API translation units passed freestanding x64
syntax checks. Build 4d0c0e46 as stage13cxxeh with the M14.13 distro.
Run the optimized compact install, then the round 184 compiler fixture
with --source-commit set to the full 4d0c0e46 Git hash and
--startup-text M14_CXX_EH3_PASS. The QEMU build and native comparison
are pending at this checkpoint. The change does not yet have evidence
for cross-module execution, nested exceptions thrown from cleanups,
foreign exceptions, nontrivial copy constructors or broad C++ runtime
compatibility. Whole-audit signoff remains 0 of 8 areas and M14.13 is open.

### Round 187 final guest results

The compact QEMU installation and two installer-free boots pass on
the ISO built from 4d0c0e46. The identical x64 PE from round 184 now
runs on Windows and installed Engacer, returning zero with the same
success marker. The probe checks the two destructor effects in order,
the secondary-base reference, and the complete object after rethrow
into the outer catch.

Compile the alternate fixture with -DNEGATIVE_CLEANUP_ORDER and run
the pinned startup harness with --startup-exit 31 and
--startup-text M14_CXX_EH3_WRONG_ORDER_REJECTED. The alternate fixture
takes the failure branch after observing the order that contradicts
the inverted expectation. It returns 31 with the expected diagnostic
on both systems.

Repeat the source-pinned run with the original Bubbles screen saver
and --expect-import-refusal. Direct3DCreate9 is the sole reported
unresolved import. The binary still fails before entry. The five
scoped controls are complete, including the build-time syntax check.
Classification: genuine native EH3 behavior for the tested typed
catch, cleanup and rethrow path. Other C++ exception paths remain
unqualified. Whole-audit signoff is 0 of 8 areas and M14.13 is open.

[Compact installation and boot](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13cxxeh-compact.json)
[Exact-byte Windows and Engacer EH3 comparison](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13cxxeh-probe.json)
[Reversed cleanup-order expectation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13cxxeh-negative-order.json)
[Original Bubbles refusal](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13cxxeh-bubbles-refusal.json)

### Round 188 - Direct3D 9 Windows reference and software triangle coverage

Compile windows_d3d9_probe.c using the Windows SDK 10.0.22621.0
headers and clang --target=x86_64-pc-windows-msvc -std=c17 -O2
-ffreestanding -fno-stack-protector. Link with kernel32.lib, user32.lib
and d3d9.lib using /nodefaultlib /timestamp:0 /subsystem:console
/entry:entry /base:0x140000000 /fixed. Windows draws and presents two
frames and rejects a different-sized readback surface. With
-DD3D9_DUMP_PIXELS the program also writes both raw targets to stdout.

Compile windows_d3d9_raster_host.c as a freestanding host DLL via
lld-link /dll /noentry /nodefaultlib. Run windows_d3d9_raster_host.py
under Python optimization with the binary readback variant and that
DLL. The isolated rasterizer matches the RGB values of every one of
the 8192 Windows pixels over two shifted and recolored triangles.
The changed-color culled calls leave the buffers intact and NaN input
is rejected. Flipping the least significant output bit in a temporary
rasterizer variant causes the comparator to fail on 300 pixels in
the first frame.

Run the original test fixture on source-pinned stage13cxxeh with
--expect-import-refusal. The guest maps the PE and rejects its missing
Direct3DCreate9 before entry. The software rasterizer does not yet
have a Direct3D device, surface or presentation path in Engacer.
Hardware acceleration is unverified. Four scoped checks completed.
Whole-audit signoff remains 0 of 8 areas and M14.13 is open.

[Windows readback and host raster comparison](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/windows-d3d9-raster-host.json)
[Exact-byte Engacer refusal](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13cxxeh-d3d9-refusal.json)

### Round 189 - connect the software renderer to the Direct3D 9 ABI

Commit 465878d1 exposes Direct3DCreate9 with a process-private software
color device. Device and surface references retain their backing
objects. It allocates a backbuffer and system-memory surfaces, clears
and rasterizes transformed vertices, copies compatible targets for
readback, and sends a copied frame through the existing compositor
presentation operation. Unsupported HRESULT methods return
D3DERR_NOTAVAILABLE. Only the implemented windowed software vertex
profile is accepted. This does not qualify hardware rendering,
textures, shaders, depth/stencil, fullscreen or the complete D3D9
interface.

The M14 Win32 runtime translation unit passed a freestanding AMD64
syntax check with warnings as errors. Build 465878d1 as stage13d3d9
with the M14.13 distro recipe. After the optimized compact QEMU run,
compare the exact round 188 PE with Windows using the pinned startup
harness and --startup-text M14_D3D9_PIXELS_PASS. The QEMU build and
guest result are pending. One of three scoped checks is complete.
Whole-audit signoff remains 0 of 8 areas and M14.13 remains open.

### Round 189 guest observations and follow-up

Stage13d3d9 passes the compact installed QEMU control. The same
Direct3D 9 probe reaches its entrypoint, then exits at check 40.
CreateWindowExW could not initially resolve STATIC because unregistered
built-in names were compared case-sensitively. Commit 3d012f5e shares
the existing case-insensitive comparison with built-in class resolution.
The fresh stage13d3dui build and exact-byte rerun are in progress.

The distinct --observe-startup path records a bounded guest attempt
without an application pass result. On the old source-pinned ISO,
Bubbles is refused before entry. On stage13d3d9, the same original
binary has zero reported unresolved imports and reaches its entrypoint,
then exits before any visible window was observed. The refusal address
0x110008788 and image base 0x110000000 give return RVA 0x8788. Disassemble
the original Bubbles.scr at RVA 0x8781 and resolve the call's IAT slot
at RVA 0x1f6f0. It is kernel32.dll!InitOnceBeginInitialize. The nearby
dynamic feature-configuration misses do not identify this call.

Commit a2e7bb85 implements Win32 one-time initialization using atomic
publication, process-private parking, retry after failed initialization
and distinct synchronous and asynchronous states. Freestanding syntax
validation passed. Native and concurrent qualification remains pending.

Classification: original Bubbles startup advances to real execution,
partial application support. The initial renderer fixture still fails
before Direct3D calls. Of the original three controls, syntax and
compact guest installation passed and the Direct3D probe failed.
Both added Bubbles observation controls completed without granting an
application pass. Whole-audit signoff remains 0 of 8 areas and M14.13 is open.

[Compact installation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3d9-compact.json)
[Exact-byte window creation failure](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3d9-window-failure.json)
[Original Bubbles entry observation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3d9-bubbles-observation.json)

### Round 190 - native Direct3D software readback and run-once reference

The stage13d3dui ISO built from 3d012f5e installs in compact QEMU and
boots twice without installer media. The unchanged round 188 PE now
returns zero on Windows and Engacer. It clears and rasterizes both
frames, verifies interior and exterior colors through surface
readback, rejects the wrong-size copy, and calls Present successfully.
The previous media refused the uppercase STATIC class before any
Direct3D operation. Classification: genuine native software rendering
and readback in the tested profile. The fixture does not establish
onscreen composition, hardware acceleration or original app rendering.

Compile windows_init_once_probe.c as a freestanding AMD64 Win32 console
PE and link its declarations from Kernel32 with /nodefaultlib,
/entry:entry, /base:0x140000000 and /fixed. Windows verifies a blocked
second thread, retry after relinquishing a failed claim, published
context and payload, asynchronous winner/loser behavior and callback
failure/retry. The same binary is queued for stage13initonce on
a2e7bb85, with a separate bounded original Bubbles observation.
The three scoped checks completed here are compact installation,
Direct3D guest compatibility and the Windows run-once reference.
Whole-audit signoff remains 0 of 8 areas and M14.13 is open.

[Compact installation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dui-compact.json)
[Exact-byte Direct3D result](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dui-probe.json)
[Windows run-once reference](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/windows-init-once-reference.json)

### Round 191 - visible Direct3D 9 software composition

Rebuild the round 188 PE fixture with -DD3D9_VISIBLE_PROBE. Launch it
with the startup harness on stage13d3dui pinned to the full 3d012f5e
commit. Pass --startup-text M14_D3D9_PIXELS_PASS and two --capture-text
arguments, M14_D3D9_FRAME_ONE and M14_D3D9_FRAME_TWO. The comparison
runs the same visible fixture on Windows and Engacer. The observer
captures QEMU displays after each completed Present.

Run windows_d3d9_present_verify.py under optimized Python with the
saved startup report and the independent Windows D3D9_DUMP_PIXELS
executable from round 188. Both 64 by 64 screen regions are visible
at x=201, y=230. All 8192 screen RGB pixels match the corresponding
Windows readback pixels. In a separate capture copy, replace pixel
(213,242) with the background and refresh its recorded hash. The
comparison exits 1 on pixel content despite the matching digest.

Classification: genuine visible software rendering for the tested
D3D9 profile. Three scoped controls completed, including the capture
mutation. This does not establish hardware or original-app rendering.
Whole-audit signoff remains 0 of 8 areas and M14.13 is open.

[Presented-frame startup report](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dui-visible-startup.json)
[Pixel comparison](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dui-screen-pixels.json)
[Frame one](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/windows-d3d9-visible-probe-captures/frame-1.png)
[Frame two](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/windows-d3d9-visible-probe-captures/frame-2.png)

### Round 192 - native run-once concurrency and original entry recheck

Build a2e7bb85 as stage13initonce and run the optimized compact
baseline. Boot the installed media and compare the round 190 probe
using --startup-text M14_INIT_ONCE_PASS and --source-commit with
the full a2e7bb85 Git hash. The same bytes return 0 on both systems,
including the timed second-thread wait, failed first claim, retry
and successful publication, async winner and rejected second completion,
and the failed initializer callback followed by a successful retry.

Use --observe-startup for original Bubbles on the same pinned build.
The entrypoint runs and the old InitOnce refusal is passed. The next
generic refusal is at 0x110003792 for image base 0x110000000. The
original call at RVA 0x378b addresses IAT RVA 0x1f818, which resolves
to USER32.dll!SetRectEmpty. No visible screen saver window was observed.
Commit 13bb2bdc implements that operation by reusing SetRect and
adds the separately imported OffsetRect. It passes x64 freestanding
syntax validation. Its native behavior and the next original
application result still need verification.

Classification: genuine native run-once behavior in the tested cases,
partial original Bubbles compatibility. The three scoped controls
completed. Whole-audit signoff remains 0 of 8 areas and M14.13 is open.

[Compact installation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13initonce-compact.json)
[Exact-byte InitOnce comparison](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13initonce-probe.json)
[Original Bubbles entry observation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13initonce-bubbles-observation.json)

### Round 193 - native RECT behavior and monitor enumeration boundary

Build 13bb2bdc as stage13d3drect and rerun the optimized compact
control. Build windows_rect_probe.c without CHECK_MONITOR_GEOMETRY
using the Windows SDK and freestanding AMD64 target, linking user32
and kernel32 with /nodefaultlib /subsystem:console /entry:entry
/base:0x140000000 /fixed /timestamp:0. Run the exact executable on
Windows and installed Engacer with --startup-text
M14_RECT_OPERATIONS_PASS. Both verify emptying, signed offset,
32-bit wraparound, guard words and NULL arguments.

Original Bubbles advances beyond SetRectEmpty and fails with return
RVA 0xfcca at a virtual call. The return RVA is not a direct import
call. The routine at RVA 0x6200 gets the desktop HDC, loads callback
RVA 0x7980 into R8, clears RDX and tail-jumps at RVA 0x623f through
IAT RVA 0x1f910, which resolves to USER32!EnumDisplayMonitors. This
matches the recorded HDC, NULL rectangle and callback arguments.
No visible Bubbles window was observed.

The source implements intersection geometry, the ANSI work-area
query and monitor enumeration from actual guest display bounds.
A temporary clipped DC is supplied for callbacks with an input DC.
Compile the reference fixture with -DCHECK_MONITOR_GEOMETRY to test
aliased intersections, an empty intersection, A/W work-area parity,
clipped desktop and HDC enumeration and a callback that stops the
scan. This extended fixture passes on Windows. The source-pinned
stage13monitor build of 25ff5701 and both guest probes are pending.

Classification: genuine native RECT behavior and partial original
Bubbles startup. Four scoped controls completed, including the
Windows extended reference. Whole-audit signoff remains 0 of 8
areas and M14.13 is open.

[Compact installation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3drect-compact.json)
[Exact-byte RECT comparison](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3drect-probe.json)
[Original Bubbles startup observation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3drect-bubbles-observation.json)

### Round 194 - monitor callbacks and the original GDI memory boundary

Source-pinned stage13monitor (25ff5701) passes the compact installed
QEMU control. The extended windows_rect_probe.c case matches Windows
on the same executable bytes. It verifies aliased intersections,
the native work area through the A/W queries, two clipped monitor
callbacks with and without a display DC, data preservation across
the callback ABI and early exit. This is a one-monitor Engacer profile.

On the exact same ISO, original Bubbles reaches the monitor callback.
The new guard return address is 0x110007a1d. At original Bubbles.scr
RVA 0x7a16 the instruction calls through IAT RVA 0x1f698, the
GDI32!CreateCompatibleDC slot. The subsequent original instructions
at 0x7a42 and 0x7aae request CreateBitmap and GetDIBits. No visible
Bubbles window was observed.

Commit ec83b20f implements process-local memory DCs, 32-bit bitmap
selection and ownership, deferred deletion of selected bitmaps,
DIB metadata/readback, and SRCCOPY from memory surfaces. Arbitrary
screen capture and unsupported bit depths or raster operations are
outside this profile. Compile windows_gdi_memory_probe.c with the
Windows SDK, kernel32.lib, user32.lib and gdi32.lib, using the same
freestanding AMD64 build options as the Direct3D probe. Windows returns
M14_GDI_MEMORY_PASS including independent checks of pixel bytes and
deferred deletion. The source-pinned stage13gdimem build and guest
comparison are pending.

Classification: genuine native monitor callback and geometry behavior,
partial Bubbles compatibility. Four scoped controls completed,
including the Windows GDI reference. Full audit signoff is 0 of 8
areas and M14.13 remains open.

[Compact installation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13monitor-compact.json)
[Exact-byte monitor comparison](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13monitor-probe.json)
[Original Bubbles monitor callback observation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13monitor-bubbles-observation.json)

### Round 195 - native GDI memory pixels and the first Bubbles dialog

Source-pinned stage13gdimem (ec83b20f) passes the installed compact
QEMU control. The original memory-DC probe bytes match the Windows
run and both return zero. The probe verifies 32-bit bitmap metadata
and readback, pixel copying to an offset, refusal of conflicting
selection, a buffer guard and delayed destruction of a selected bitmap.

The same original Bubbles.exe now remains running over the bounded
observation and creates a visible dialog with the message
"Unspecified error encountered." This is evidence of original
application UI execution, with no Bubbles rendering qualification.
The last reported dynamic miss is USER32!EnumDisplayDevicesW.
Temporal proximity does not prove that it caused the dialog.

Commit 7a3f2a6c adds enumeration of the real single guest display
profile and namable current display settings. The Direct3D software
adapter now exposes that profile's monitor and current mode and
checks the supported windowed formats. SetupAPI monitor interface
IDs and unsupported profiles are explicitly refused. Commit d85fc9d1
also routes CreateFontW through native logical font allocation.
The display and extended font reference fixtures both pass on
Windows. The source-pinned stage13display build and three guest
runs are pending.

Classification: genuine native memory GDI and partial original
Bubbles startup. The five scoped controls completed, including
the compact boot, GDI guest comparison, original Bubbles startup
observation and two Windows reference fixtures. Whole-audit signoff
remains 0 of 8 areas and M14.13 remains open.

[Compact installation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13gdimem-compact.json)
[Exact-byte GDI memory probe](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13gdimem-probe.json)
[Original Bubbles dialog observation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13gdimem-bubbles-observation.json)

### Round 196 - display and font verification, original Bubbles /s

Source-pinned stage13display (7a3f2a6c) passes the installed compact
QEMU control. Windows and Engacer agree on the exact-byte display
inventory and extended GDI font probes. The display test connects
the Direct3D adapter monitor to USER32 enumeration and display mode
queries. The font test checks the requested logical fields, selection,
measured text and object lifetime. It does not compare the shape
of rasterized fonts.

With no arguments, original Bubbles still shows the same error
dialog even though EnumDisplayDevicesW is now available. The new
--startup-arg option launches the same PE bytes via CreateProcessW.
The separate Windows startup-args probe checks /s, a quoted argument,
a non-ASCII character and a trailing backslash in the child. Both
systems confirm the exact parsed arguments.

Original Bubbles launched with --observe-startup --startup-arg /s
creates its visible D3DSaverWndClass window as a child. It then exits
1 on a guarded call. Return RVA 0x1075f corresponds to the original
instruction at RVA 0x10758 calling IAT RVA 0x1f640, which is GDI32
ExcludeClipRect. This run records window creation and native failure;
it does not prove animated output.

Commit e9bb7318 adds actual exclusion geometry for retained draws
and supported GDI bitmap blits. The extended memory probe compiled
with CHECK_CLIP_EXCLUSION verifies both reported region complexity
and an excluded destination pixel on Windows. The source-pinned
stage13clip build, the native clipped-blit probe and the original
/s retest are pending.

Classification: genuine native display, font and argv behavior in
the checked profile, partial original Bubbles execution. Seven
scoped controls completed. Whole-audit signoff remains 0 of 8 areas
and M14.13 is open.

[Compact installation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13display-compact.json)
[Display and current mode](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13display-probe.json)
[Font and GDI comparison](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13display-font.json)
[Exact child arguments](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13display-startup-args.json)
[Original no-argument mode](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13display-bubbles-observation.json)
[Original screen saver mode](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13display-bubbles-saver.json)

### Round 197 — native clipping and original screen saver frames

Source e9bb731805ab16256a615d844a70c97f060b2c2f, build
5d7b4774caff560a455d2f6d80d17312. The compact installation passed.
The identical x64 GDI probe produced M14_GDI_MEMORY_PASS on Windows
and Engacer, including a complex exclusion region and a destination
pixel preserved by the clip during BitBlt.

The unmodified Bubbles.scr launched with /s created D3DSaverWndClass
and was still running when the observation ended. The capture observer
from 205c2e13 was run against the pinned e9bb7318 ISO. Both captured
PNG hashes match the report. Compare RGB pixels in the Pillow crop
(30, 60, 1250, 680). The first frame has 756,400 pixels of RGB
(243, 246, 250). The second has 756,301 of that color and 99 changed
pixels in crop-relative bounds (934, 593, 944, 611). These captures
provide no evidence of screen saver animation. Follow-up will trace
the actual Direct3D device and interface calls.

Classification: genuine GDI clipping in the exercised path, partial
original Bubbles execution. Full audit signoff remains 0 of 8 areas
(0% formally signed off). M14.13 is open.

[Compact installation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13clip/compact.json)
[GDI clipping probe](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13clip/original-windows-gdi-clip-probe-startup.json)
[Original screen saver observation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13clip/original-Bubbles-observation-args-window.json)

### Round 198 — original Direct3D adapter queries

Source 205c2e132d5bd0e27882657b307c563dc950c98d. Compact QEMU
installation and two disk-only starts passed on the diagnostic ISO.
Both Bubbles /s window captures have the same SHA-256. The recorded
unavailable-method calls originate at RVAs 0xf3fb and 0xf652.
Disassemble the original Bubbles.scr, whose preferred image base is
0x140000000, around 0x14000f3f2 and 0x14000f649 with llvm-objdump -d.
The load before each indirect dispatch reads the IDirect3D9 vtable
at offset 0x28 and 0x70 respectively, corresponding to slots 5
(GetAdapterIdentifier) and 14 (GetDeviceCaps). Both slots default to
the unavailable handler in user/windows8/d3d9-device.inc. The trace
contains no CreateDevice profile rejection in this run.

Classification: partial original application execution. Capability
discovery must describe actual renderer support before retesting
device creation and pixels. Full audit signoff is 0 of 8 areas (0%).
M14.13 remains open.

[Compact installation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dtrace/compact.json)
[Original call trace and captures](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dtrace/original-Bubbles-observation-args-window.json)

### Round 199 — Direct3D software adapter and capability discovery

Source 05390a873b9c9603336d5be78468f0843facc7b2. The Windows SDK x64
probe checks adapter identity, invalid adapter rejection, API and device
capability agreement, and the previous render and readback results.
The identical binary exited zero and emitted M14_D3D9_PIXELS_PASS
on Windows and Engacer. An initial run with a mistyped expected marker
was rejected on Windows before guest execution. The archived report
uses the correct marker and includes both results.

Bubbles /s no longer records the four Direct3D adapter query failures.
The two captured frames have identical SHA-256, and the trace contains
no CreateDevice profile rejection. The software provider advertises
zero texture and shader capabilities. Determine which capability or
windowing decision prevents device creation before adding a feature.

Classification: genuine adapter query and rendering behavior within
the exercised software profile, partial original Bubbles execution.
Full audit signoff remains 0 of 8 areas (0%). M14.13 remains open.

[Compact installation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dcaps/compact.json)
[Windows SDK probe](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dcaps/original-windows-d3d9-caps-startup.json)
[Original screen saver trace and captures](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dcaps/original-Bubbles-observation-args-window.json)

### Round 200 — original screen saver fullscreen device check

Source b54d5580a9a407c1cc4c9e23b02edc1676f706b6. The compact QEMU
installation and two disk-only starts passed. The pinned original
Bubbles.scr /s run logged three CheckDeviceType rejections at return RVA
0xf6d5. The call at RVA 0xf6d0 dispatches IDirect3D9 vtable slot 9.
Each call requested fullscreen X8R8G8B8 for both display and backbuffer.
The original binary queried HAL, SW and REF in that order. The current
software renderer's CheckDeviceType rejects fullscreen before any
CreateDevice profile rejection is observed. A crop from (30,60) to
(1250,680) shows just 99 changed RGB pixels in a 10 by 18 cursor-sized
region. This is insufficient to qualify animation.

Classification: partial Direct3D and original application execution.
Fullscreen requires an actual owned presentation path and a full-size
pixel test with teardown before the API can advertise support. Whole
audit signoff remains 0 of 8 areas (0%). M14.13 remains open.

[Compact installation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dtype/compact.json)
[Fullscreen query trace and captures](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dtype/original-Bubbles-observation-args-window.json)

### Round 201 — fullscreen presentation contract audit

Severity: high for original fullscreen application compatibility.
Classification: partial implementation. At audited source b54d5580,
user/windows8/d3d9-device.inc:440 submits a copied client-area frame
over WUI_PRESENT_GL1413. kernel/windows8/image148.inc:8 validates the
window owner and thread, and lines 10–20 bound and copy the frame.
The installed Bubbles observation in round 200 exercises the unsupported
fullscreen query. The code review below explains why relaxing that
query alone cannot provide physically fullscreen output.

- kernel/desktop/session.c:741–767 draws native chrome before foreign
  content. kernel/desktop/windows144.inc:43 always insets that content
  by one horizontal pixel and 40 top pixels. Neither path tests for an
  active fullscreen presentation.
- kernel/desktop/session.c:927–943 draws the taskbar after all ordinary
  windows. An ordinary frame covering those coordinates would still be
  overdrawn. kernel/desktop/windows144.inc:115–125 also computes client
  hit testing and input using the framed offsets.
- kernel/windows8/image148.inc:10 limits one copied image to 4 MiB.
  1280×800×4 fits at 4,096,000 bytes. 1920×1080×4 requires 8,294,400
  bytes and fails before composition. The 2,048-page global retained
  budget at line 17 includes the previous frame until replacement.

Remediation: use a compositor-owned fullscreen presentation for the
current physical mode with a validated foreground window and device
lifetime. Drawing and input must use the same output rectangle. Restore
ordinary composition when focus or ownership ends. Keep the existing
memory limits explicit when negotiating the mode. Independently compare
edge and interior pixels, including the former taskbar area, and verify
restoration and resource reclamation after normal release and exit.
Retest the original executable after the independent full-frame test.

Whole-audit signoff remains 0 of 8 areas (0%). M14.13 remains open.

### Round 202 — first verified fullscreen software frame and desktop restore

Source 5730603930b1807373a8c12fce06164d8d82f393, build
96169f607e1c11de106ef12175214b57. Compact QEMU installation and
two disk-only starts passed. The Windows SDK probe built with
D3D9_VISIBLE_PROBE and D3D9_FULLSCREEN_PROBE drew two different frames
and read back its render target before presenting. The guest process
exited zero. No Windows host comparison was performed in this round.

Run tests/m14/windows_d3d9_fullscreen_verify.py with the archived
fullscreen observation JSON. The verifier reconstructs each expected
1280×800 frame from the fixture geometry. On both captures, 1,023,901
of 1,024,000 RGB pixels match and all 99 differences are confined to
the same cursor box. The foreground triangle moved between frames.
Three pixels in the taskbar region returned to the taskbar color after
Release while the probe window was still alive. Changing the bottom-left
pixel of a temporary capture and recomputing its hash failed the verifier.

The original Bubbles /s passes the HAL fullscreen type check and
now reaches five previously unreachable CheckDeviceFormat calls
(IDirect3D9 slot 10, original return RVAs 0x10bff, 0x10d02, 0x10d78,
0x10dea, 0x10e5c). Both of its captures are still identical.
The tested fullscreen path is software, current-mode, 1280×800 and
scale 2. Mode changes, larger backbuffers, lost-focus and process-exit
tests, and original rendered output remain open.

Classification: genuine fullscreen output and ordinary desktop restore
in the checked profile, partial original application execution. Full
audit signoff remains 0 of 8 areas (0%). M14.13 remains open.

[Compact installation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dfull/compact.json)
[Fullscreen probe and captures](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dfull/original-windows-d3d9-fullscreen-observation.json)
[Independent pixel comparison](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dfull/pixels.json)
[Rejected edge mutation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dfull/negative-edge.json)
[Original Bubbles trace and captures](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dfull/original-Bubbles-observation-args-window.json)

### Round 203 — fullscreen cleanup on process exit

Use the round 202 ISO and compile the Windows SDK fixture with the
additional D3D9_EXIT_WITH_FRAME_PROBE define. Run the updated observer
with --observe-image-cleanup and both frame markers. The fixture
exits with 67 while holding its window, Direct3D device and live
fullscreen frame. No application release marker is present.

The kernel retained-image page counter was 0 before launch, 1,000
at each frame capture, and 0 after exit. The two presented PNGs match
the corresponding normal-release PNGs byte for byte. The independent
verifier checks those physical pixels and the restored taskbar after
exit. The measured counter covers compositor image pages. Process
allocation accounting and focus-loss paths need separate checks.

Classification: genuine cleanup of the copied fullscreen frame on
process exit in the tested software profile. Full audit signoff remains
0 of 8 areas (0%). M14.13 remains open.

[Exit observation with page counters](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dfull/original-windows-d3d9-fullscreen-exit-observation.json)
[Exit pixel verification](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dfull/exit-pixels.json)

### Round 204 — real D16 comparison and original device creation

Source ed17878e54cff7b6176ab0fdda07f58439da4bc7. The compact QEMU
installation and disk-only boots passed. Build the Windows SDK fixture
with D3D9_DEPTH_PROBE. The same x64 binary passed on Windows and Engacer.
It queried D16, enabled a depth surface, cleared it, drew an overlapping
farther triangle, and checked that the nearer color was preserved in
the actual render target. In a separate freestanding raster probe,
the original header exited 0. A temporary copy with the less-equal
test changed to unconditional success exited 55. Compile the archived
probe next to either header using clang --target=x86_64-pc-windows-msvc
-std=c17 -O2 -ffreestanding -fno-stack-protector and link with
kernel32.lib /nodefaultlib /entry:entry /subsystem:console.

The original queried depth formats D16, D24X8, D24S8, D24X4S4 and D32.
It now passes format selection and reaches CreateDevice, which rejects
the requested profile. The call at RVA 0x10350 dispatches IDirect3D9
slot 16 and returns to 0x10355. Both visible captures remain identical.
The trace does not identify which field of the creation request failed.

Classification: genuine D16 storage and comparison in the exercised
software path, partial original Bubbles execution. Other depth and
stencil formats remain unsupported. Full audit signoff is 0 of 8 areas
(0%). M14.13 remains open.

[Compact installation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3ddepth/compact.json)
[Exact-byte Windows and Engacer D16 comparison](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3ddepth/original-windows-d3d9-depth-startup.json)
[Depth mutation results](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3ddepth/raster-depth-mutation.json)
[Original device creation attempt](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3ddepth/original-Bubbles-observation-args-window.json)

### Round 205 — original swap-effect rejection

The compact QEMU installation and two disk-only starts passed on
22fdab2701e7599add3304e4deb52650bc983eee. Bubbles /s queried a
fullscreen mode, then asked CreateDevice for a windowed device with
zero backbuffer dimensions, one X8R8G8B8 backbuffer, D16 depth,
software vertex processing and D3DSWAPEFFECT_COPY (3). The expanded
rejection trace shows that the software provider required DISCARD
(1) even for a windowed device. This is the identified CreateDevice
blocker on the measured run.

Commit b990ab5c admits single-buffer windowed COPY presentation
through the existing copied frame path. A Windows SDK probe built with
D3D9_COPY_PROBE and D3D9_DEPTH_PROBE verified on Windows that foreground
and background pixels survive Present. Its exact-PE Engacer comparison
and the original Bubbles retest are pending.

Classification: partial original application execution. Full audit
signoff remains 0 of 8 areas (0%). M14.13 remains open.

[Compact installation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dparam/compact.json)
[Original presentation parameters](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dparam/original-Bubbles-observation-args-window.json)

### Round 206 — windowed COPY confirmed and an ANSI registry guard reached

Source b990ab5c0d2c8a721d5179d4a472ab3f53c49030. Compact QEMU
installation and disk-only boots passed. The initial COPY probe
encountered a QMP timeout in the launcher before execution. A fresh
run on the same recorded ISO passed. With D3D9_COPY_PROBE and
D3D9_DEPTH_PROBE, the identical x64 binary verified that render-target
foreground and background pixels survived Present on both systems.

The original Bubbles /s no longer records a CreateDevice profile
rejection. It exits 1 on advapi32.dll!RegOpenKeyExA, then the native
launcher propagates exit 1. No screen captures were taken before that
exit. At b990ab5c this export and RegQueryValueExA were fatal guards in
user/windows8/guarded-ui144.inc:90–91, although the owned registry path
was available for Unicode callers. Commit 8a16bdd2 replaces the ANSI
guards with conversion through that same registry path. The Windows
SDK ANSI probe passed on Windows. The native comparison is pending.

Classification: genuine COPY backbuffer preservation in the measured
software path, partial original Bubbles execution. Full audit signoff
remains 0 of 8 areas (0%). M14.13 remains open.

[Compact installation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dcopy/compact.json)
[Exact-byte Windows and Engacer COPY comparison](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dcopy/original-windows-d3d9-copy-startup.json)
[Original ANSI registry guard](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dcopy/original-Bubbles-observation-args-window.json)

### Round 207 — ANSI registry comparison and original rendering prerequisites

Source 8a16bdd2d36ce801e984c4f7ab4c1d85287c39e9. Compact QEMU
installation and disk-only boots passed. The identical x64 Windows
SDK probe wrote data through the Unicode registry path, then read
REG_MULTI_SZ and REG_DWORD through ANSI calls. It checked the ANSI
byte count, ERROR_MORE_DATA with a short buffer, and an absent value.
Both Windows and Engacer exited zero.

Original Bubbles /s passes the previous ANSI registry guard and stays
active. Its two QEMU captures remain identical. Disassemble the
original file around preferred VAs 0x14000b91e and 0x140013b80.
The recorded return RVAs 0xb92a and 0x13b8c identify device vtable
slots 44 (SetTransform) and 23 (CreateTexture). The first call sets
transform state 2 (VIEW). The second requests A8R8G8B8 default-pool
texture storage, level count zero and D3DUSAGE_AUTOGENMIPMAP.
Correct remediation needs transforms consumed by drawing and mipmap
data that is actually generated and sampled.

Classification: genuine ANSI registry reads in the exercised path,
partial original Bubbles execution. Full audit signoff remains 0 of
8 areas (0%). M14.13 remains open.

[Compact installation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13regansi/compact.json)
[Exact-byte ANSI registry comparison](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13regansi/original-windows-registry-ansi-startup.json)
[Original Direct3D device calls](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13regansi/original-Bubbles-observation-args-window.json)

### Round 208 — transform rendering first comparison fails

Source 464495306ed1b9ba33dc38a4ace6f323b80233c1. The compact
installation passed. The Windows SDK transform fixture compiles
with D3D9_TRANSFORM_PROBE and draws an identical model-space triangle
under two different view matrices. The same binary passed on Windows
and failed on Engacer at pixel check 55. The instrumented binary
showed correct first-frame pixels and background where the translated
triangle should have appeared. A further diagnostic variant with an
added bounding-box readback produced both expected triangle bounds.
Those variants do not override the failed original comparison.

The old DrawPrimitiveUP entry point did not save nonvolatile XMM
registers around its call into an SSE2 transform routine. The Windows
caller is entitled to retain values in those registers. Commit
6452ede1 enables SSE2 on the entry point itself to preserve the
Windows calling convention. The exact original test binary is being
rerun against that build.

Original Bubbles /s no longer records the SetTransform rejection.
It still records CreateTexture at 0x13b8c. The two screen captures
remain identical. Classification: partial transform implementation
and partial original application execution. Full audit signoff
remains 0 of 8 areas (0%). M14.13 remains open.

[Failed exact-byte comparison](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dxform/original-windows-d3d9-transform-startup.json)
[Pixel diagnostic](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dxform/original-windows-d3d9-transform-diagnostic-observation.json)
[Bounds diagnostic](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dxform/original-windows-d3d9-transform-bounds-observation.json)
[Original Bubbles trace and captures](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dxform/original-Bubbles-observation-args-window.json)

### Round 209 — exact transform comparison after SIMD ABI fix

Source 6452ede12ff5ee90c05082fd36257e4a121f3178. The installed-guest
probe uses the exact same SHA-256 as the failed round 208 binary.
It now exits zero and prints M14_D3D9_PIXELS_PASS on Windows and
Engacer. The second triangle moves to the expected position under the
new view matrix. The only production change between these two builds
is enabling SSE2 on the Windows DrawPrimitiveUP entry point. The
compiled object now contains prologue saves and epilogue restores for
all XMM6–XMM15 registers. This supports the ABI diagnosis and explains
why a test binary with different register allocation could hide it.

Classification: genuine unlit XYZ transform and shading for the
tested view translation. Broader clipping, projection and texture
coverage remain open. Full audit signoff remains 0 of 8 areas (0%).
M14.13 remains open.

[Compact installation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dxabi/compact.json)
[Exact-byte transform comparison](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dxabi/original-windows-d3d9-transform-startup.json)
[Compiled register save and restore](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dxabi/draw-up-xmm.txt)

### Round 210 — texture upload and generated mip storage

Source 495371a558334e1dd4c68a9487e1ec91d2e37f0a. The Windows SDK
fixture built with D3D9_TEXTURE_PROBE passed on Windows and Engacer.
It locks and fills a system-memory texture, creates a default-pool
autogen destination, checks the exposed top level, uploads data,
and requests mip generation. The guest probe does not observe
generated sublevels in a draw. The isolated production mip filter
probe verifies actual ARGB values for point and linear filtering,
including a 1×4 chain. Replacing linear filtering with point
filtering in a temporary header makes that probe exit 60.

Original Bubbles /s no longer records CreateTexture rejection.
It reaches texture slot 18 (GetSurfaceLevel), at call RVA 0x13c28
and return RVA 0x13c2d. The call leaves the initialized output
pointer null. The original executable subsequently dereferences
that pointer at 0x13c42 and exits 1. Its surface accessor and
texture sampling need functional implementations and native pixel
tests. The observed legacy exception-filter path is also incomplete.

Classification: genuine bounded storage, upload and isolated
mip filter behavior, partial texture rendering and original
application execution. Full audit signoff remains 0 of 8 areas
(0%). M14.13 remains open.

[Compact installation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dtex/compact.json)
[Exact-byte texture upload comparison](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dtex/original-windows-d3d9-texture-startup.json)
[Mip filter mutation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dtex/mip-filter-mutation.json)
[Original missing surface accessor](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dtex/original-Bubbles-observation-args-window.json)
[Direct3D 9 automatic mipmap semantics](https://learn.microsoft.com/en-us/windows/desktop/direct3d9/automatic-generation-of-mipmaps)

### Round 211 — shared texture surfaces and original frame clear

Source f7540445864094ee9290eddd6ae0ec21c57d7b15. Compact QEMU
installation and disk-only boots passed. Build the Windows SDK fixture
with D3D9_TEXTURE_PROBE and D3D9_TEXTURE_SURFACE_PROBE. The identical
binary passes on Windows and Engacer. A staging pixel written through
a surface is visible via the texture lock. UpdateSurface succeeds and
the staging surface remains readable after release of the original
texture reference. Destination texture sampling still needs coverage.

Bubbles /s no longer faults on the null surface and stays active.
The screenshot crop (30,60,1250,680) changes from flat RGB
(243,246,250) to flat black across all 756,400 pixels. This confirms
visible window output changed but shows no animation. The new
unavailable-call trace identifies device slot 69 (SetSamplerState,
return RVAs 0xc5f5 through 0xc711) and slot 67 (SetTextureStageState,
starting at 0xc72f). Reproduce with llvm-objdump at the original PE
image base 0x140000000 and read the vtable offsets 0x228 and 0x218
before each indirect dispatch. Functional state changes need to affect
the sampled texels and rendered pixels.

Classification: genuine surface aliasing and reference lifetime in
the measured software profile, partial original Bubbles execution.
Full audit signoff remains 0 of 8 areas (0%). M14.13 remains open.

[Compact installation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dsub/compact.json)
[Exact-byte surface comparison](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dsub/original-windows-d3d9-subresource-startup.json)
[Original sampler and stage trace](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dsub/original-Bubbles-observation-args-window.json)

### Round 212 — sampled mip pixels and original viewport requirement

Source 99f37f7f7f906308549c1ceed67f9e9a1ba86970. Compact
installation and disk-only boots passed. Build the Windows SDK fixture
with D3D9_TEXTURE_PROBE and D3D9_TEXTURE_SAMPLE_PROBE. The identical
binary reads back black from the top level and RGB (18, 27, 36) from
the generated first mip, over separately cleared backgrounds. It
binds the texture before dropping the application reference, so
successful pixels also exercise retained binding ownership.

Original Bubbles /s remains running. The captured content at
(30,60,1250,680) is black except for 99 cursor-area pixels in the
first capture. The repeated unavailable-call RVAs 0x9ef1 and 0x9fd7
both follow device vtable offset 0x178, slot 47 (SetViewport).
The unmodified executable changes viewport state while rendering.
A correct implementation needs to affect transformation, clipping
and clears. Animation remains unverified.

Classification: genuine generated mip sampling in the tested software
path, partial original Bubbles execution. Full audit signoff remains
0 of 8 areas (0%). M14.13 remains open.

[Compact installation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dsamp/compact.json)
[Exact-byte generated mip pixel comparison](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dsamp/original-windows-d3d9-sample-startup.json)
[Original viewport trace and captures](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dsamp/original-Bubbles-observation-args-window.json)

### Round 213 — viewport transformation and clipping

Source d952908c2d528522bebe7a293f0d56f7f2a3c55c. Compact
installation and disk-only boots passed. Build the Windows SDK fixture
with D3D9_VIEWPORT_PROBE. The same binary on Windows and Engacer reads
three independent render-target samples: transformed foreground
inside the viewport, cleared background inside the viewport, and
the preserved prior color outside. It restores the default viewport
and runs the original two frame checks.

The original screen saver no longer calls an unavailable viewport
method. Its central crop is flat black except for 99 pixels at the
cursor. The trace reports no further unavailable device vtable
methods, but it does not trace every invalid parameter return. Black
pixels still leave original animation unverified.

Windows accepted and retained a viewport extending beyond the target
in two separate diagnostic runs. This differs from the documented
invalid-viewport behavior for impossible geometry. The initial Engacer
implementation rejected any extension. Commit ad1e6f96 allows bounded
extension and clips the writes to the render target. The padded edge
probe passed on Windows and its native comparison is pending.

Classification: genuine viewport output in the measured software
profile, partial original Bubbles execution. Full audit signoff
remains 0 of 8 areas (0%). M14.13 remains open.

[Compact installation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dview/compact.json)
[Exact-byte viewport comparison](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dview/original-windows-d3d9-viewport-startup.json)
[Original screen saver trace and captures](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dview/original-Bubbles-observation-args-window.json)
[Direct3D 9 viewport reference](https://learn.microsoft.com/en-us/windows/desktop/direct3d9/viewports-and-clipping)

### Round 214 — viewport beyond the backbuffer and original draw topology

Source ad1e6f96fc4f2052f2ecad4f6b0f698e58133be4. Compact QEMU
installation and two disk-only boots passed. Build the Windows SDK
fixture with D3D9_VIEWPORT_PROBE and D3D9_EXTENDED_VIEWPORT_PROBE.
The exact x64 binary accepts a 16×16 viewport starting at (60,60)
with a 64×64 target. It reads back the cleared corner at (63,63) and
the prior color outside the viewport at (59,59) on both systems.

The original screen saver remains running and its captures are
identical. Static disassembly identifies DrawPrimitiveUP calls
with primitive 6 (triangle fan) and stride 28 at 0xae0f–0xae2a
and elsewhere. The prior renderer accepted only primitive 4,
triangle list. Commit d4a674c0 implements fans and strips using
shared rasterization and alternate strip winding. The Windows SDK
textured topology fixture passed on Windows. The same binary and
a delayed original-image capture are pending on QEMU.

Classification: genuine bounded extended viewport output in the
measured software profile, partial original Bubbles execution.
Full audit signoff remains 0 of 8 areas (0%). M14.13 remains open.

[Compact installation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dedge/compact.json)
[Exact-byte edge viewport comparison](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dedge/original-windows-d3d9-viewport-extent-startup.json)
[Original screen saver observation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dedge/original-Bubbles-observation-args-window.json)

### Round 215 — original Bubbles draws a textured shape

Source d4a674c08a944de702dc29fc8b0b830afd66c25a. Compact installation
and disk-only boots passed. The same Windows SDK binary verifies
textured strips and fans with clockwise-front winding, sampling
interior pixels from both triangles after upload. It passed on
Windows and Engacer.

The unmodified Bubbles /s remains running. The first capture shows
the pre-render window background. The second, taken roughly eight
seconds later, clearly shows a colored bubble near the lower-left of
the black client area. In the crop (30,60,1250,680), 13,312 pixels
differ from black in the late frame, including the visible cursor.
This is original rendered output. The two captures do not establish
movement between initialized frames. The new delayed observer allows
that separate check. Alpha blending is implemented in fd129b90 and
its exact native pixel comparison is pending.

Classification: genuine original rendered output in the measured
software profile, partial original application qualification. Full
audit signoff remains 0 of 8 areas (0%). M14.13 remains open.

[Compact installation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dtris/compact.json)
[Exact-byte topology comparison](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dtris/original-windows-d3d9-topology-startup.json)
[Original screen saver observation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dtris/original-Bubbles-observation-args-window.json)
[Original rendered bubble](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dtris/Bubbles-captures/observe-2.png)

### Round 216 — rendered bubble changes between initialized frames

The original Bubbles /s run on the round 215 ISO uses the observer
from b398d1ce with --observe-window-delay 5 and
--observe-window-interval 4. It captures two initialized frames from
the same window at 5.016 and 9.344 seconds after first visibility.
Both capture digests match the report. The cursor is outside the
Pillow crop (1,40,400,739). ImageChops.difference of the RGB crops
finds 7,540 differing pixels. The nonblack bounding boxes are
(6,618,219,699) and (7,618,220,699), crop-relative. The visible bubble
shifts horizontally and its colors change. Both captures show the
native desktop chrome and taskbar, so this is windowed software
rendering. Frame rate, alpha fidelity, fullscreen placement and
hardware acceleration require their own qualification.

Classification: genuine changing output of the unmodified Bubbles
binary in the observed QEMU software profile. Full audit signoff
remains 0 of 8 areas (0%). M14.13 remains open.

[Original delayed observation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dtris/original-Bubbles-observation-args-window-delayed.json)
[First initialized frame](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dtris/Bubbles-captures-delayed/observe-1.png)
[Second initialized frame](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dtris/Bubbles-captures-delayed/observe-2.png)

### Round 217 — measured alpha output and VMware close-gate failure

Source fd129b90eda939cdd8d19234aa36395cbe99f79d. The D3D9_ALPHA_PROBE
fixture reads back a red source with alpha 128 blended over blue as
RGB (128,0,127). A second triangle with the same alpha fails a strict
greater-than-128 alpha test and preserves blue. The exact x64 binary
passed on Windows and Engacer. Compact installation and disk-only
boots passed. The original Bubbles screen still shows a colored bubble
in the late capture. No Windows visual parity is claimed.

The separate VMware run used the exact round 215 ISO and failed the
7-Zip close-pixel gate after observing successful process completion.
The captured frame still shows the original window. Source
11b2bbca retains the same pixel threshold and observes the framebuffer
for up to eight seconds after completion. This distinguishes a delayed
repaint from a window that remains visible. The earlier failed frames
are preserved and the same ISO retest is pending.

Classification: genuine software alpha blend and alpha discard in the
checked path. VMware close behavior remains unverified on this image.
Full audit signoff remains 0 of 8 areas (0%). M14.13 remains open.

[Compact installation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dalpha/compact.json)
[Exact-byte alpha comparison](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dalpha/original-windows-d3d9-alpha-startup.json)
[Original alpha-build trace](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dalpha/original-Bubbles-observation-args-window.json)
[Failed VMware report](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dtris/vmware-first-run/results.json)

### Round 218 — VMware repeat and original WinUSB boundary

VMware UEFI with Secure Boot off installed the exact round 215 ISO,
then booted the same disk twice with the ISO disconnected. The original
7-Zip MSI installed and its file manager opened, moved and closed.
Independent stopped-disk readback matches the original MSI payload
SHA-256. The moved window matched 99.973% of the original interior.
The first after-close sample matched only 0.0314%. Because the passing
run cleared on its first sample, the retry does not establish why the
first run captured the file manager still visible. Both runs remain
reported.

The exact round 217 alpha ISO also ran file_control1413_native.py
--driver --reference-driver winusb --image-revision stage13d3dalpha.
The private test driver exercised fresh buffered and pending values,
concurrent removal admission, cancellation and a successful follow-up
request. The reported retained page delta is zero. The local original
winusb.sys is still refused before DriverEntry at
ntoskrnl.exe!KeLeaveCriticalRegion. The test passes by verifying
that explicit refusal. It provides no original USB transfer coverage.

Classification: demonstrated VMware install, boot and measured original
7-Zip window lifecycle on the passing run, with an earlier close-gate
failure. Genuine private fixture behavior and partial privileged driver
coverage. Full audit signoff remains 0 of 8 areas (0%). M14.13 remains open.

[VMware repeat](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dtris/vmware-retest/results.json)
[First VMware result](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dtris/vmware-first-run/results.json)
[Private WDM and original WinUSB results](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dalpha/wdm-winusb.json)

### Round 219 — registry evidence gate skipped by optimized Python

Severity: high for test evidence. Classification: Potemkin test gate
under optimized Python. The predecessor of commit 4c2912b0 used
assertions at tests/m14/registry143_native.py:29,41,44,53 for build
identity, native success markers, retained pages and restart readback.
The report could reach passed=true even with those checks removed
by optimization.

Extract the old restart assertion from the predecessor of 4c2912b0
using ast.parse and compile that statement with optimize=0, 1 and 2.
Provide output without M143_REGISTRY_RESTART_PASS. The old gate
rejects in mode 0 and accepts in modes 1 and 2. Repeat by compiling
the replacement require_registry_marker function and calling it
with the same output. It rejects in all three modes. The other
three gates are now unconditional as well. Python syntax compilation
and the extracted-gate negative control passed. The local historical
M14.3 baseline report exists, but its matching ISO manifest is absent,
so the old native scenario was not rerun here.

The M14.13 two-app observer now accepts current revisions with actual
manifest, digest and optional source-commit validation. A deliberately
wrong commit was rejected before guest execution. The valid A/B
lifecycle is in progress. Full audit signoff remains 0 of 8 areas
(0%). M14.13 remains open.

[Registry optimization negative control](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/registry143-check-optimization.json)

### Round 220 - Exact-image QEMU ownership and vCPU retests

Both observers completed against build ae85b3529db395a9dd30811ca008e219
from fd129b90eda939cdd8d19234aa36395cbe99f79d, ISO SHA-256
849ad9a308c08dd9df6658516e75fc40c0d60a5aeabfbde3e83f1a99a2a95ab0.

Run tests/m14/private_services1412_native.py with --gpu,
--image-revision stage13d3dalpha, --source-commit set to the commit
above, --remove-active-gpu-service and --reinstall-with-live-gpu-peer.
The test exercised removal and reinstall of A while B retained its own
GPU service, interrupted repair recovery, and persistence across reboot.
Classification: genuine ownership behavior for these fixture services.

The WHP observer exercised nested SVM, refusal without SVM, stale vCPU
handle rejection, guest halt, an unmapped GPA exit at 0x6000, sibling
cancellation, emulated port input/output and zero retained pages.
Classification: genuine behavior for the tested QEMU fixture. Physical
hardware, original WinUSB initialization and general WHP application
compatibility remain unverified by these two runs. Full audit signoff
remains 0 of 8 areas, with individual checks passing.

[Two-app QEMU report](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dalpha/private-services-gpu-reinstall.json)
[WHP QEMU report](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dalpha/whp.json)

### Round 221 - Historical publication readback can skip checks

Severity: high for test evidence. Classification: Potemkin test gate
under optimized Python. At $base, tests/m14/final_readback5.py:76
used an assertion for the GitHub release tag and asset count on the
path to recording passed=true. The observer checked release metadata;
this check did not validate downloaded asset bytes.

The negative control extracts the actual release gate from each
revision using ast.parse and compiles it with optimize=0, 1 and 2.
It supplies the expected tag and 20 assets, a wrong tag with 20
assets, and the expected tag with 19 assets. The old gate accepts
both invalid records under optimization. The replacement rejects
them at every level and accepts the expected record at every level.
All 19 readback assertions were replaced with unconditional checks.
The complete live historical readback was not rerun.

Full audit signoff remains 0 of 8 areas. M14.13 remains open.

[Publication readback negative control](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/final-readback5-optimization.json)

### Round 222 - SVM observer could skip all guest checks

Severity: high for test evidence. Classification: Potemkin test gate
under optimized Python. Before this change tests/m14/svm1413_native.py
used assertions at lines 29 and 55-72 for the baseline, guest output,
CPU feature refusal, interrupt exit, and retained pages.

The extracted HLT gate rejects empty output and a wrong result in
normal Python. At optimization levels 1 and 2, the old gate accepts
both. The new gate rejects both at all three optimization levels and
accepts the exact marker. The ten predicates were preserved and
their guards were exercised separately with controlled pass and fail
outcomes. The historical SVM guest scenario was not rerun here. The
current-image WHP execution in round 220 is a separate observer.

Full audit signoff remains 0 of 8 areas. M14.13 remains open.

[SVM observer negative controls](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/svm1413-check-optimization.json)

### Round 223 - Historical SVM image rerun with optimized Python

The local ISO hash matched the baseline receipt
(e4d85fb8a161328d6cb4436e427ad6eea422328dc2cf3fdf8064a4468d8d404f)
and the baseline and manifest both identified build
efaebfbd5f9d34ea129d52418b70c516. The guest booted from a clone of
the corresponding installed baseline disk.

Run python -O tests/m14/svm1413_native.py --image-revision
stage13svmfault. Exit 0. The installed guest returned AX=0x141a on
HLT, reported a nested page fault at 0x1000, and refused the same
selftest with SVM disabled. Both CPU profiles returned to their
initial guest page count. Classification: genuine implementation
for the tested QEMU fixture.

Adding --preemption demands the additional BX marker. The same
historical guest did not emit it and the test exited 1 at the
unconditional gate. This is a runtime negative control for the
observer, not a qualification of interrupt preemption. The previous
results.json remained on disk after that failed invocation and was
replaced by the subsequent successful run. Consume the exit status
and the fresh report together. Full audit signoff remains 0 of 8.

[Successful native rerun](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/svm1413-fault-results.json)
[Rejected invocation guest log](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/svm1413-fault-preemption-rejected.log)

### Round 224 - Failed SVM reruns left stale success receipts

Severity: medium for evidence integrity. Before this change
tests/m14/svm1413_native.py:30,90 never invalidated a previous
results.json before beginning a rerun. Round 223 observed that
a failed real guest run left the earlier success report readable.

The observer now invalidates its previous receipt before opening
the manifest or launching a guest. Reproduce sequentially on the
round 223 image with an existing success receipt. Run the observer
under python -O with --image-revision stage13svmfault --preemption.
It exited 1 and results.json was absent. Run it again without
--preemption. It exited 0 and freshly wrote passed=true with the
same ISO hash, HLT result, page fault address and zero retained
guest pages for both profiles. These runs share an output directory
and were executed sequentially. Full audit signoff remains 0 of 8.

### Round 225 - Historical WHP image runs the SVM interrupt fixture

Run python -O tests/m14/svm1413_native.py --image-revision
stage13whp --preemption after verifying the ISO SHA-256 against
the compact installed baseline receipt. Build
4fbcc0bda15ac1606d6f60e1a5c4f2ba and ISO SHA-256
a8f38c8fa6d30c6b37748f6e6897af822e81e2515e995f941c12d98ab5da9e2f
matched. The guest was booted from a clone of the corresponding
installed baseline disk.

Exit 0. Serial output recorded HLT with the expected AX and BX,
port and MSR exits 0x7b and 0x7c, an unmapped read at 0x1000,
and an external interrupt exit 0x60. The SVM-disabled profile
refused execution and both profiles retained zero guest pages.
Classification: genuine implementation for this fixed nested QEMU
fixture. The physical AMD path and broader guest compatibility
remain unverified. Full audit signoff remains 0 of 8 areas.

[WHP image SVM report](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/svm1413-whp-results.json)
[Nested SVM serial output](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/svm1413-whp-nested.log)

### Round 226 - M14.13 acceptance reconciliation

The criteria at docs/milestones/m14-13.md:455-479 were compared
with the recorded native runs. Mixed per-image observations cannot
qualify a final build. Each row remains open.

| Criterion | Strongest observed evidence | Remaining acceptance test |
| --- | --- | --- |
| Original callers perform measured device work | A stock Bubbles binary produces changing rendered output in QEMU. Original WinUSB is rejected before DriverEntry at KeLeaveCriticalRegion. | Run original callers for each declared device profile, including actual I/O on the supported hardware. |
| Two apps retain separate device state through lifecycle operations | A/B fixture services retain separate VirGL contexts during A removal/reinstall and recover after interrupted repair on stage13d3dalpha. | Repeat with original device clients on the declared shared physical device and cover A update and fault. |
| Device and resource failure paths | On stage13d3dalpha the WHP fixture rejects a stale vCPU handle and confirms cancellation and page reclamation. The WDM fixture covers supported synthetic I/O. | Qualify device reset, removal, timeout, failed allocation, cancellation and privilege refusal on the same candidate across the declared profiles. |
| Simultaneous and exclusive arbitration | Simultaneous fixture GPU clients were observed. | Demonstrate exclusive device contention, refusal and safe transfer of ownership after teardown. |
| Privileged driver contracts | Original WinUSB import refusal is reproducible. The private WDM path provides scoped fixture evidence. | Resolve the APC and WDF contracts required by original drivers, then demonstrate driver initialization and actual owned I/O. |
| Measured overhead and recovery | QEMU test receipts include scoped page or GPU context reclamation. | Measure attributable CPU, RAM, VRAM, DMA, latency, I/O and idle costs for the declared profiles. |
| Final source, artifacts and documentation | Separate development images passed scoped QEMU and VMware checks. | Qualify one final image, including a physical Dell boot if claiming support, then read back the release and manuals. |

The historical SVM preemption pass in round 225 is guest-side
evidence for the fixed QEMU payload. It does not resolve any
physical qualification row. M14.13 remains open and full audit
signoff remains 0 of 8 areas.

[Original WinUSB refusal](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dalpha/wdm-winusb.json)
[A/B VirGL retest](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dalpha/private-services-gpu-reinstall.json)
[Current-image WHP fixture](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dalpha/whp.json)
[Same-image VMware retest](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dtris/vmware-retest/results.json)

### Round 227 - Explicit WinUSB verdict in the WDM receipt

Classification: partial implementation. The fixture report at
tests/m14/file_control1413_native.py:465-470 now distinguishes
overall test success from original driver compatibility. The exact
stage13d3dalpha ISO was rerun in QEMU using --driver
--reference-driver winusb --image-revision stage13d3dalpha.
The private test driver exercised fresh buffered and pending values
and returned to its initial retained page count. The original
winusb.sys image was again refused before DriverEntry at
ntoskrnl.exe!KeLeaveCriticalRegion. The receipt records the refusal
and original_driver_compatibility_verified=false. The fixture
return code is 0 because the expected refusal was observed.

No physical transfer was exercised. M14.13 remains open and
full audit signoff remains 0 of 8 areas.

[Scope-explicit WinUSB retest](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dalpha/wdm-winusb-scope-retest.json)

### Round 228 - Original HID class driver refusal on the same candidate

Classification: partial implementation. Severity: high for original
HID driver acceptance. Run tests/m14/file_control1413_native.py
--driver --reference-driver hidclass --image-revision stage13d3dalpha
with the matching compact installed baseline. The observer loads
the local Windows System32/drivers/hidclass.sys bytes. Their SHA-256
is 550a5ff35559ea9805feca5f5c739a61a82fa1dea62d5ae2758b222fc10a3a4a.

On the same QEMU image as round 227, the guest recorded
ntoskrnl.exe!RtlRegisterFeatureUsageProvider as the first unresolved
import and refused the driver before DriverEntry. The private
fixture completed new buffered and pending requests and returned
to its initial retained page count. The genuine fixture behavior
does not qualify the original HID driver. To qualify that driver,
implement its required NT and HIDPARSE contracts and demonstrate
descriptor parsing, delivery to the owner, and queued read completion
on disconnect. The first unresolved import is only the first observed
blocker. Full audit signoff remains 0 of 8 areas.

[Original HID refusal and WDM fixture results](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dalpha/wdm-hid-scope-retest.json)

### Round 229 - Exclusive HDA arbitration on the current audit image

Run tests/m14/private_services1412_native.py --audio --audio-contention
--image-revision stage13d3dalpha --source-commit
fd129b90eda939cdd8d19234aa36395cbe99f79d. The source pin, manifest and ISO
checks passed. The installed QEMU test used two AppIds with private
test executables and WAV data. A foreign stop preserved A's active
stream, B received busy error 170 while A owned the output, and B
played after A stopped. The recording contained 12,000 owner-prefix
frames followed by B's 28,800 exact PCM frames.

Classification: genuine exclusive arbitration for the virtual HDA
fixture. This repeats the older stage13audit arbitration evidence on
the alpha build and fills the virtual HDA contention case in the
round 226 matrix. Original audio callers, physical audio and other
exclusive device classes remain unverified. Full audit signoff
remains 0 of 8 areas.

[Two-owner audio retest](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dalpha/private-services-audio-contention.json)

### Round 230 - In-flight USB removal on the current audit image

Run python -O tests/m14/usb_transfer_detach1413_native.py
--image-revision stage13d3dalpha, then repeat with --uas. Both
installed QEMU runs passed on build ae85b3529db395a9dd30811ca008e219
and ISO SHA-256
849ad9a308c08dd9df6658516e75fc40c0d60a5aeabfbde3e83f1a99a2a95ab0.
Each run removed a throttled xHCI storage device while a transfer was
in flight. BOT returned seven DMA pages and UAS returned eight.
Both runs left the two backing images byte-identical and imported
3,072 independently randomized bytes from the replacement. The
readback matched after a disk-only restart.

| Transport | Replacement file SHA-256 | Observed disconnect |
| --- | --- | --- |
| BOT | ebd256fdb32f001fbfb5acb9aae2b36167855a6c504d0c2d5ed63b8db096ca23 | 109 ms |
| UAS | 8c15af6f5bd39509813c1572b27310baf042993147ea7cbc646394b19910fedf | 172 ms |

Classification: genuine native xHCI storage removal and recovery
on the two tested virtual transports. The measurements are individual
host-observed timings. Physical USB and original WinUSB remain open.
Full audit signoff remains 0 of 8 areas.

### Round 231 - Direct3D cursor method has no cursor behavior

Classification: Potemkin implementation of IDirect3DDevice9::ShowCursor.
Severity: medium for the Windows graphics ABI. At
user/windows8/d3d9-device.inc:689,708-712, device slot 12 points to
d3d9_no_memory_query. That handler ignores its object and always
returns zero. The neighboring cursor-position slot dispatches to
an explicit unsupported handler. The texture-memory query at slot
4 also returns a constant zero, with no allocator measurement.

Reproduce by extracting the single d3d9_no_memory_query definition
from line 689, defining MS empty and d3d9_device as any dummy
struct, and compiling a host probe that calls the definition twice.
It prints 0 0. Check the slot 12 assignment in the source to match
that result to ShowCursor. This is source-level behavior with a host
probe, not a guest UI observation. ShowCursor must use the requested
visibility and return the previous state. Implement the cursor
backing image, visibility and position through the owned window
or compositor, and verify visible pixels plus a show/show/hide
sequence. For texture memory, measure the supported texture pool
or document its absent estimate. Neither gap is repaired in this
round. Full audit signoff remains 0 of 8 areas.

[Microsoft ShowCursor contract](https://learn.microsoft.com/en-us/windows/win32/api/d3d9helper/nf-d3d9helper-idirect3ddevice9-showcursor)
[Microsoft texture memory query contract](https://learn.microsoft.com/en-us/windows/win32/api/d3d9/nf-d3d9-idirect3ddevice9-getavailabletexturemem)

### Round 232 - Software texture memory uses the real allocator state

Replaced the unconditional zero in Direct3D device slot 4 with an
estimate from the runtime allocator used by software textures. It
counts reusable blocks plus uncommitted heap capacity bounded by
free physical memory. The API rounds to the nearest MiB. This is
a coarse estimate of software allocation capacity, with fragmentation
and allocation overhead left to the allocator.

The extracted production functions passed four host cases covering
heap capacity, physical scarcity, occupied blocks and released blocks.
The runtime and API translation units generated freestanding x64
objects at -O2. No installed guest was rebuilt for this change in
this round. Cursor visibility from round 231 remains open.
Full audit signoff remains 0 of 8 areas.

### Round 233 - Native negative control for the texture memory query

The historical stage13d3dalpha installed guest mapped and executed
a Windows SDK x64 probe using the public Direct3D device vtable.
The probe exits 130 if its initial available texture memory is
below 4 MiB or is not rounded to MiB. Otherwise it allocates a
1024x1024 A8R8G8B8 system-memory texture, requires the estimate to
fall by 4 MiB, releases the texture, and requires the original
estimate to return. The historical guest exited 130 in CPL3 with
no missing imports, as expected from the constant-zero handler.
The guest-only observer itself returned 0 because it records
observations; the authoritative process result is native_exit.

A separate clean checkout of 3aa061c2 is building stage13texmem
for the positive guest test. The negative control alone does not
qualify the replacement. Full audit signoff remains 0 of 8 areas.

[Historical guest negative control](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dalpha/texture-memory-negative-control.json)

### Round 234 - Clean build and native texture memory positive control

Built stage13texmem from detached source
3aa061c2c189f1c85c8fbcc30893f245152a0b0b. The compact QEMU test
installed the image and booted twice without installer media. The
budget probe then ran on the installed guest with the source pin
and ISO hash checked. The exact PE from round 233
(b03a657b162a0bd9a341f942477115cb04ea5da3bc0732c8cd18abf4b74173d1)
now exited 0 and emitted M14_D3D9_TEXTURE_BUDGET_PASS. Its
4 MiB texture allocation reduced the query by 4 MiB, and release
restored the initial estimate. Both conditions are checked before
the marker. The old image exited 130 with that same executable.

The fixture is reproducible from tests/m14/windows_d3d9_probe.c
with D3D9_TEXTURE_BUDGET_PROBE and the x64 Windows SDK. The
tracked build was byte-identical to the tested PE after normalizing
the COFF timestamp. Classification: genuine query for the tested
software process heap. Cursor composition remains open.
Full audit signoff remains 0 of 8 areas.

[Clean installation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13texmem/compact.json)
[Native positive control](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13texmem/texture-memory-positive.json)

### Round 235 - Native cursor negative control

Build tests/m14/windows_d3d9_probe.c with D3D9_CURSOR_PROBE and
the x64 Windows SDK. On the exact installed stage13texmem QEMU
image from round 234, the probe created a 32x32 ARGB system
surface and wrote a magenta pattern through LockRect. The next
operation, SetCursorProperties with hotspot (4,5), returned
unavailable. The guest exited 138, before its ShowCursor state
sequence. The recorded PE SHA-256 is
c88d441b60673f607bacbffc5b6aa6d6bb6f0262edf8d8432461b15290bfbcab.

The native window broker currently stores only a per-process
system cursor ID (kernel/windows8/ui144.inc:37,261,317).
Its desktop bridge selects one of the system cursor shapes
(kernel/desktop/windows144.inc:45,78). A complete Direct3D path
needs an owned cursor bitmap, hotspot, position and a compositor
overlay, plus release on device and window teardown. The state
sequence is necessary but needs accompanying visible output checks.
The guest test confirms the earlier incomplete-API finding.
No cursor production change was made. Full audit signoff remains
0 of 8 areas.

[Native cursor negative control](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13texmem/cursor-negative-control.json)

### Round 236 - Native Direct3D software cursor composition

Commit c1b84775 implements the 32x32 ARGB cursor path. The
window broker copies pixels into an owned page and associates
the image, hotspot, visibility and position with the device and
window. The compositor blends the image over the framebuffer
and restores the background when hidden. Device and window
teardown release the owned state.

The clean stage13cursor build installed in QEMU and booted twice
from disk without installer media. The x64 probe completed the
show/show/hide/hide previous-state sequence and moved the
cursor to (300,240) with hotspot (4,5). The independent verifier
matched every pixel across both 1280x800 screenshots. The shown
image had exactly 256 magenta pixels and the hidden image had
zero. A host control changed one pixel while updating its hash;
the pixel verifier still rejected the altered screenshot. The
reported compositor image count returned to zero after exit.

Classification: genuine cursor composition for this fullscreen
32x32 QEMU path. Wider cursor formats, physical graphics and
original application cursor use remain unverified. Full audit
signoff remains 0 of 8 areas.

[Compact installation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13cursor/compact.json)
[Cursor test and capture hashes](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13cursor/cursor-observation.json)

### Round 237 - Same-image VMware installation and QEMU regression

The stage13cursor VMware starter build ID and embedded ISO SHA-256
match the QEMU compact installation from round 236. Reproduce
with python -O tools/release/vmware_starter14.py and python -O
tests/m14/vmware4.py, both with --stage 13 --image-revision
stage13cursor. The blank-disk installation passed and the installed
disk booted twice with the ISO disconnected. This VMware profile
uses UEFI with Secure Boot off.

An original 7-Zip MSI installed and the file manager opened, moved
and closed. The stopped VMware disk had the exact expected PE hash.
The first after-close sample still matched 99.973% of the moved
window. The next sample matched 0.0314%. This run directly observed
the transient that the earlier round 218 retry could not reproduce.

The same-ISO QEMU process-level regression independently passed
the 4 MiB texture allocation and recovery query from round 234.
The VMware run qualified install, boot and the observed original
window operations. Direct3D cursor pixels were checked in QEMU.
Physical hardware and Secure Boot remain unverified. Full audit
signoff remains 0 of 8 areas.

[VMware installation and application receipt](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13cursor/vmware.json)
[VMware close timing samples](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13cursor/vmware-close-observations.json)
[QEMU texture query regression](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13cursor/texture-memory-regression.json)

### Round 238 - Secure Boot refusal on the exact current unsigned media

The exact stage13cursor ISO and raw USB were tested in pinned
secure OVMF under QEMU TCG with SMM enabled. Each enrolled case
used its own copy of the historical test enrollment. Both boot
entries were explicitly refused with Access Denied before any
Engacer loader output. With fresh unenrolled variable templates,
both exact media reached the installer and reported the expected
kernel build ID. The initial observer also demanded a trust-policy
serial line from the unsigned loader, so it recorded these two
control cases as failures. The receipt preserves that result and
adds the separately verified kernel and installer observation.

Independent extraction compared EFI.IMG from the ISO with the
EFI GPT partition from USB. Both contain the same BOOTX64.EFI
SHA-256 and its PE32+ certificate directory is empty. Source
media and the original enrolled variables hash stayed unchanged.

Classification: genuine virtual firmware rejection of unsigned
media. The older signed owner-enrolled qualification does not
carry over to this candidate. No physical Dell test took place,
and no claim is made about the cause of the earlier black screen.
Full audit signoff remains 0 of 8 areas.

[Exact-media security policy observations](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13cursor/secure-boot-rejection.json)

### Round 239 - Current source boots with Secure Boot under enrolled OVMF

Built stage13cursec from the same clean source commit c1b84775
as stage13cursor, with fresh disposable owner signing via
secure.prepare and owner.streaming_efi_builder. This is a separate
signed artifact with its own build ID and media hashes. The temporary
test private key was removed after signing.

Run the native1 xHCI USB installation at the compact 1280x800
resolution with 512 MiB and pinned OVMF secure firmware, SMM and
copied enrolled variables. The install and both unforced boots
from disk passed. The wrapper used 512 MiB in QEMU; the original
compact receipt labels its default 128 MiB. The published audit
receipt records the actual configuration. All four loader entries
report SecureBoot=1, SetupMode=0 and successful payload SHA-256
verification. The ISO digest identifies the companion artifact.
This run booted the raw USB image and the installed disk.

Classification: genuine Secure Boot for the owner-enrolled virtual
profile. Dell hardware and factory OEM trust remain unverified.
Full audit signoff remains 0 of 8 areas.

[Signed installation and verified boot markers](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13cursec-enrolled-install.json)

### Round 240 - Exact signed ISO and live integrity negative controls

The signed stage13cursec companion ISO from round 239 reached the
installer in the same pinned, owner-enrolled OVMF profile. The
loader reported SecureBoot=1, SetupMode=0 and verified both
payload hashes. That run stopped at the installer.

Two separate copies of the signed raw USB changed one byte each
at the end of KERNEL.ELF (offset 22341551) and INIT.BIN (25428855).
The offsets were resolved through the GPT EFI partition and FAT
cluster chains. The EFI executable and all other bytes were left
unchanged. Boot each copy over xHCI with its own clone of the
enrolled variable store. Both loaders reported the enforced
firmware policy and rejected the payload with exit 69 before
kernel entry. The original signed USB hash still matched.

Classification: genuine signed live payload enforcement in the
owner-enrolled virtual profile. Factory trust and physical boot
are still unverified. Full audit signoff remains 0 of 8 areas.

[Signed ISO and payload corruption controls](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13cursec-payload-controls.json)

### Round 241 - Native isolation and scheduler controls on one image

Both observers now admit isolated current stage 13 revisions and
check the actual ISO digest, manifest and booted build ID. Run
python -O tests/m14/isolation_diagnostic_native.py --revision
stage13cursor with and without --mutate-probe. The installed
unmodified diagnostic recorded the ordered invalid-opcode and
page-fault outcomes and reported isolation pass. The disposable
Calculator probe mutation changed the first exception to vector
13. The kernel contained it and the System Monitor diagnostic
reported failure. The observer passes the mutation case by
requiring exactly that failure sequence.

Run python -O tests/m14/thread_native2.py --image-revision
stage13cursor --preemption --cycles 3. The four-thread Windows
fixture recorded 32 CPU-only handoffs per run. Reversing the
priority assignments reversed the measured worker order.
Both virtual CPUs halted during timed sleep. All three measured
process closes retained zero pages. The fixture substituted
7z.exe on a clone and is identified as synthetic in the report.

Classification: genuine fault containment for these probes and
genuine scheduler effects for the tested ready-thread workloads.
This leaves cross-process fairness, sustained memory pressure
and broader isolation profiles open. Full audit signoff remains
0 of 8 areas.

[Isolation diagnostic](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13cursor/isolation-diagnostic.json)
[Fault mutation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13cursor/isolation-diagnostic-mutation.json)
[Scheduler and thread teardown](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13cursor/thread-preemption.json)

### Round 242 - Native Windows memory-pressure probe

Build tests/m14/memory_pressure_native.c as a freestanding x64
console PE with kernel32.lib and entry, then run it through
original_sqldiff_audit.py --revision stage13cursor --startup-exe
with --observe-startup on the pinned installed image. Require
guest native_exit=0 and M14_MEMORY_PRESSURE_PASS.

On the 128 MiB QEMU guest, two 16 MiB VirtualAlloc blocks were
mapped and touched. The next allocation returned error 8 while
36,610,048 bytes of guest physical memory were still free.
The probe reread every written page, freed a block, verified
double-free refusal, reallocated the same address, and observed
a zero-initialized first byte on each reused page. The measured
free bytes before, under load and after release were 70,262,784,
36,610,048 and 70,164,480. Releasing both data blocks recovered
all 8,192 data pages. The pre-allocation free-memory baseline
still differed by 24 pages while the process was running.

The source guards per-process owned pages in
kernel/windows8/process.c:31,256 and rolls back partially mapped
pages at lines 327-333. This result is consistent with that
owned-page limit. It does not show global exhaustion or establish
the cause or lifetime of the remaining 24 pages. Classification:
genuine bounded allocation, refusal and reuse in this profile.
Full audit signoff remains 0 of 8 areas.

[Memory allocation and reuse guest receipt](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13cursor/memory-pressure.json)

### Round 243 - External page counts through pressure and process teardown

Build the updated memory_pressure_native.c and repeat the round 242
command with --observe-managed-pages. The VM observer reads the
kernel stats symbol via QMP before and during the process and after
exit. The guest probe holds its allocations for 600 ms to make the
pressure sample observable. It again returned 0 with the expected
allocation refusal, zero-filled address reuse and payload checks.

Kernel-managed pages measured 1,048 before launch, 9,555 at the
observed peak and 1,052 after exit. The strict initial equality check
failed on the four-page baseline change. A second successful launch
on the same guest measured 1,052 before and after, showing no further
retention in this repeat. This does not identify those first four
pages or separately attribute the 24 pages seen in the in-process
measurement. Neither a fully unchanged cold baseline nor an
accumulating leak was observed in these trials.

Classification: genuine bounded memory pressure and process cleanup
with a four-page first-use residual of unresolved origin. Full audit
signoff remains 0 of 8 areas.

[Independent managed page measurements](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13cursor/memory-pressure-teardown.json)

### Round 244 - Attribute the four cold-start pages to the transition stack

At kernel/windows8/process.c:528 prepare_transition8 allocates
four global kernel entry stack pages the first time Windows CPL3
runs. It installs writable supervisor-only NX PTEs and retains
the stack for later transitions. The process-owned allocator is
separate. Observe the actual entry_pt slots for TRAP8 before
launch and after both exits using --observe-managed-pages.

Two fresh installed QEMU boots on stage13cursor ran the pressure
probe and a minimal control importing only Sleep and ExitProcess.
In both, the four slots were empty before launch and held four
distinct physical pages after exit. All entries had the expected
present, writable, supervisor-only and NX bits. The four exact
mappings were reused on the repeat. Total managed pages moved
from 1,048 to 1,052 on the first launch, then stayed at 1,052.
The control never requests a VirtualAlloc. The four-page cold
residual in round 243 is the kernel transition stack in these runs.

This does not independently attribute the smaller in-process
allocator baseline difference from round 242. Full audit signoff
remains 0 of 8 areas.

[Pressure probe PTE readback](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13cursor/memory-pressure-transition-pages.json)
[Minimal process control](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13cursor/transition-allocation-control.json)

### Round 245 - Previously unseen original Windows findstr with random input

Classification: partial Windows CRT compatibility. Severity: high
for this original binary. The Windows reference ran the local
System32/findstr.exe with /L and a seeded literal against a
32-row ASCII file. The independent Python selection and Windows
stdout agreed on all five randomly placed matches. The receipt
records the seed, exact matches and SHA-256 of the file and PE.

Reproduce the guest with original_sqldiff_audit.py --revision
stage13cursor --startup-exe pointing at that findstr.exe,
--startup-input sample.txt, --startup-arg=/L and the recorded
literal and guest file path, and --observe-startup. The isolated
stage13cursor guest mapped the unmodified PE and then refused it
before entry. The first unresolved import was msvcrt.dll!_splitpath_s,
followed by secure string, file stream, character classification,
locale and time APIs. The diagnostic limit stopped after 24
unresolved entries, so the recorded list is not exhaustive.

Remediation: implement and independently verify the required
CRT contracts in the generic runtime, then rerun the same input
and a seeded no-match control. The observed refusal is explicit.
The application did not perform the requested search in Engacer.
Full audit signoff remains 0 of 8 areas.

[Original findstr comparison and import trace](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13cursor/original-findstr-comparison.json)

### Round 246 - Generic bounded CRT strings for original binaries

The findstr import inventory identified three missing functions
with shared CRT behavior. The msvcrt provider now implements
strcpy_s, strncpy_s and strcat_s in user/windows8/crt-strings1413.inc.
The implementations bound capacity, terminate the result, handle
zero count and _TRUNCATE, and report the applicable errno on
parameter and range errors. They use the existing CRT errno cell.

A seeded host differential (seed 1413246) compiled the actual
production functions into a host DLL and compared 600 inputs per
operation against Windows msvcrt.dll. All 1,800 cases matched
return values, errno, success bytes and overflow guards. Failure
checks compared the specified empty destination and preserved
bytes beyond capacity. The M14 API translation unit passed a
freestanding x64 compile check. Native guest coverage and the
remaining findstr imports are open. Full audit signoff remains
0 of 8 areas.

[Windows differential results](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13cursor/crt-secure-strings-differential.json)

### Round 247 - Exact ABI comparison and original findstr retest

Build tests/m14/crt_secure_strings_native.c as a freestanding
x64 console PE with kernel32.lib and an msvcrt import library
exporting strcpy_s, strncpy_s, strcat_s and _errno. On the old
stage13cursor image the PE failed before entry with all three
string imports unresolved. The same PE ran in Windows and on
stage13crtstr, a clean build of 0a500c70 installed and restarted
twice in QEMU without media. Both executions returned 0 and
emitted ad0397da over the 600 seeded operations. This is native
ABI evidence for the three scoped functions.

The original findstr.exe and exact input from round 245 were
retested on stage13crtstr. None of the three repaired exports
appeared among the unresolved imports. The original process
still stopped before entry with _splitpath_s first. The list
now also reaches fgets, isalnum and isxdigit before hitting
the diagnostics cap. Actual original application search remains
unverified. Full audit signoff remains 0 of 8 areas.

[Old-image negative control](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13cursor/crt-secure-strings-negative.json)
[Native ABI comparison](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13crtstr/crt-secure-strings-positive.json)
[Original findstr retest](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13crtstr/findstr-import-retest.json)

### Round 248 - Generic narrow CRT path splitting

The next unresolved findstr import, msvcrt.dll!_splitpath_s, now
parses drive, directory, base filename and extension in the
runtime's single-byte locale. It validates optional output buffer
pairs and capacities before copying any component. On invalid
arguments or short buffers it clears supplied nonempty destinations
and reports CRT errno.

A host differential compiled the production implementation and
matched Windows msvcrt.dll on all 1,600 cases, with seed 1413248.
Cases included drive-relative, UNC, slash and backslash separators,
empty components, dot files, absent outputs and undersized buffers.
The comparison checked error codes, errno, resulting strings and
bytes beyond capacity. The M14 API unit passed its freestanding
x64 syntax check. Multibyte locale behavior and native ABI execution
for this export are still unverified. Full audit signoff remains 0
of 8 areas.

[Windows path split differential](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13crtstr/crt-splitpath-differential.json)

### Round 249 - Installed CRT path ABI control

The clean image stage13split from 848a2ced installed in QEMU and
booted from disk twice without installer media. Build the Windows
x64 fixture tests/m14/crt_secure_strings_native.c with
CRT_SPLITPATH_PROBE and link the msvcrt import names including
_splitpath_s. The exact PE refused by stage13crtstr at the
unresolved path import executed successfully in Windows and the
new guest. Both emitted 2aed3678 over 600 prior string operations
and 240 path cases covering valid paths and failure handling.

The unchanged original findstr.exe and sampled input from round
245 still failed before application entry. The first unresolved
import is now msvcrt.dll!clock. The staged data and PE hashes
match the previous observations. This verifies the path export
in the declared narrow locale and does not qualify original
findstr execution. Full audit signoff remains 0 of 8 areas.

[Old-image negative control](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13crtstr/crt-splitpath-negative.json)
[Native path ABI comparison](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13split/crt-splitpath-positive.json)
[Original findstr retest](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13split/findstr-import-retest.json)

### Round 250 - CRT clock and core narrow text operations

The msvcrt provider now implements clock using elapsed monotonic
milliseconds since init_win8 recorded process startup. A backwards
reading or a value beyond signed 32-bit clock_t returns -1.
The existing multibyte lead-byte classifier now feeds _splitpath_s
when a supported DBCS code page is active. The provider also
implements C-locale narrow classification, case conversion,
reject-set scanning and narrow string comparisons.

Compiled production text entry points matched Windows msvcrt
on 1,542 classification cases, 1,800 string comparisons or
conversions and 1,400 valid encoded paths across seven code
pages. Five controlled clock cases covered zero, elapsed time,
backward time and overflow boundaries. The full freestanding
M14 API unit passed its syntax check. Native timer execution and
the remaining original findstr stream/locale surface stay open.
Full audit signoff remains 0 of 8 areas.

[Differential cases and clock limits](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13split/crt-text-clock-differential.json)
[Microsoft CRT clock contract](https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/clock?view=msvc-170)

### Round 251 - Native elapsed-time and CRT text comparison

The clean 6267743f source checkout built stage13crttext, installed
in QEMU and restarted twice from disk without the ISO. Build
tests/m14/crt_text_clock_native.c with the x64 Windows SDK and
the named imports from msvcrt.dll. Run the exact PE in Windows
and with original_sqldiff_audit.py --revision stage13crttext
--startup-exe and --startup-text "M14_CRT_TEXT_CLOCK 15f70e4e".

Both executions returned 0 and produced the same checksum. The
clock advanced during a real 180 ms Sleep and agreed with the
measured GetTickCount64 interval within 50 ms. The probe also
checked C-locale character classes and case operations, and a
CP932 path whose trail byte resembles a backslash. The exact PE
was refused by the previous stage13split loader on the missing
text and time imports.

The unchanged original findstr.exe still stops before entry.
The first unresolved import is now fopen. The visible remainder
includes CRT streams, formatting and locale, NT text conversion,
and Windows API-set exports. The diagnostic remains capped at
24 entries. Classification: genuine implementation for the
verified calls, partial original application compatibility.
Full audit signoff remains 0 of 8 areas.

[Previous-image negative control](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13split/crt-text-clock-negative.json)
[Native time and text comparison](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13crttext/crt-text-clock-positive.json)
[Original findstr retest](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13crttext/findstr-import-retest.json)

### Round 252 - Real CRT file streams and byte-exact persisted output

Commit 1ceb6625 connects fopen, fclose, fgets and _fileno to
process-owned Win32 file handles. Supported stream reads and writes
reuse the native file path and enforce text CRLF and Ctrl-Z behavior.
The kernel append operation selects end-of-file and writes within
the same dispatch. Existing fputc, fputs and fflush can now operate
on owned streams.

The clean stage13crtfile image installed in QEMU and booted twice
from disk. The same x64 fixture refused by stage13crttext for four
missing stream imports passed in Windows and Engacer. Run
tests/m14/crt_streams_native.c linked to msvcrt and kernel32, then
original_sqldiff_audit.py --revision stage13crtfile --startup-text
M14_CRT_NATIVE_STREAMS_PASS --startup-readback
engacer-crt-stream-1413-7d2f.txt with that PE. The stopped native disk
contained exactly the 19 output bytes written to the Windows scratch
directory. The fixture checks the missing file error, descriptor
mapping, text write, binary append, and distinct text/binary reads.

Classification: genuine stream operations for the tested modes.
Legacy CRT mode modifiers, standard-stream closing, and a+ trailing
Ctrl-Z handling remain open. The original findstr now reaches
_setmode as its first unresolved import and still stops before entry.
Full audit signoff remains 0 of 8 areas.

[Previous-image negative control](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13crttext/crt-streams-negative.json)
[Native file stream and persisted-byte comparison](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13crtfile/crt-streams-positive.json)
[Original findstr retest](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13crtfile/findstr-import-retest.json)

### Round 253 - Verify native file and mapping exports through API sets

Commit dfb79aeb adds ANSI wrappers over the existing file attribute,
search and working-directory providers. It routes three additional
API-set contracts to the implemented symbols for OEM file mode,
lstrlenA and CreateFileMappingA. The developer-host Windows loader
resolved all six names from the exact contracts. The new aliases
route only the named symbols, without asserting support for whole
DLL surfaces.

The clean stage13apiset image installed in QEMU and booted twice
from disk. The exact x64 test PE imported six functions from five
named API-set contracts, verified by llvm-readobj --coff-imports.
It was refused on the older stage13crtfile image. The same bytes
ran successfully in Windows and Engacer, toggled file encoding,
changed working directory, queried actual and missing files,
enumerated a wildcard match with its size, and wrote to and read
an anonymous mapped section after the handle closed. Reproduce
from tests/m14/ansi_apiset_native.c with import libraries named
for those contracts and verify the M14_ANSI_APISET_PASS marker.

The original findstr test retains 17 unresolved imports on this
image, down from 23 in round 252, and still stops before entry.
Console, localization, delay-load and CRT requirements remain
open. Full audit signoff remains 0 of 8 areas.

[Microsoft API-set loader model](https://learn.microsoft.com/en-us/windows/win32/apiindex/api-set-loader-operation)
[Previous-image negative control](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13crtfile/ansi-apiset-negative.json)
[Native API-set comparison](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13apiset/ansi-apiset-positive.json)
[Original findstr retest](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13apiset/findstr-import-retest.json)

### Round 254 - Real descriptor translation mode and numeric CRT exports

The CRT stream backend now applies text or binary translation to
both standard streams and opened file descriptors. _setmode changes
the active mode and returns the previous mode. Invalid flags and
unavailable descriptors return an error. The implementation uses
the existing CRLF and Ctrl-Z stream path. Unicode translation
modes are outside this implementation.

Implemented _itoa_s, _ultoa and C-locale _strncoll. The production
functions matched Windows msvcrt in 2,400 seeded host cases,
including INT32_MIN, unsigned nondecimal representations, short
buffers and invalid radix. The differential uncovered Windows'
range-error precedence when a one-byte buffer and invalid radix
coincide; the final implementation matches it. The M14 API
translation unit passed a freestanding x64 warning-clean syntax
check. Native _setmode and original application retests remain
open. Full audit signoff remains 0 of 8 areas.

[Windows numeric and collation differential](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13apiset/crt-number-collation-differential.json)
[Microsoft CRT translation mode contract](https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/setmode?view=msvc-160)

### Round 255 - Descriptor-mode executable and negative control

The standalone x64 test in tests/m14/crt_mode_native.c writes three
lines while switching text to binary and back on the same descriptor.
It tests rejection of an invalid mode and reads the file back in
binary mode. The expected bytes are alpha CR LF, beta LF, gamma CR LF.
The test also checks that changing stdout mode returns its prior mode.

Compile the probe with clang targeting x86_64-pc-windows-msvc using
-O2 -ffreestanding -fno-stack-protector. Link with lld-link using
/timestamp:0 /entry:entry /subsystem:console /nodefaultlib, the Windows
SDK x64 kernel32.lib, and an x64 msvcrt.dll import library exporting
fopen, fclose, fputs, fgetc, fflush, _fileno, _setmode and _errno.
Run it in a writable scratch directory. The positive marker is
M14_CRT_MODE_PASS and the exit code must be zero.

The exact executable passed on Windows. The prior clean stage13apiset
image mapped it but reported msvcrt.dll!_setmode as unresolved and
returned exit 1 before dispatching its entry point. The new image must
still pass the exact same executable and stopped-disk comparison.
Full audit signoff remains 0 of 8 areas.

[Prior-image negative control](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13apiset/original-windows-crt-mode-observation.json)

The clean stage13crtmode ISO from 46ca19fd installed in QEMU and
started twice with no installer medium. The same probe exited zero
on Windows and Engacer. An independent comparison after guest shutdown
read all 19 bytes from the installed disk and matched the Windows file.
This qualifies ANSI mode switching on owned descriptors and return
values on stdout. Stdout bytes themselves were not compared.

[Clean QEMU installation and boots](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13crtmode/qemu-compact.json)
[Windows comparison and disk readback](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13crtmode/original-windows-crt-mode-startup.json)

The unchanged Microsoft findstr.exe and seeded input were retested on
the same ISO. Unresolved imports fell from 17 to 13. The program still
stops before dispatching its entry point, with sprintf_s the first
unresolved import. This remains a partial compatibility implementation.

[Retest of unmodified Microsoft findstr](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13crtmode/findstr-import-retest.json)

### Round 256 - Historical acceptance evidence under Python optimization

High severity for evidence integrity. In tests/m12/verify_components.py
the desktop_state cardinality assertion disappeared with Python -O.
The old parser accepted two copies of each section and reported only
the first sizes. M12.1 acceptance could also reach its passed=True
writers with its assertion gates removed. Several M12 and M13 stages
import this shared resource parser.

The map parser now rejects missing or duplicate sections in both
modes. Reproduce in a temporary map with the following lines, then
append both lines again and call desktop_state on the result.

    0 0 10 1 kernel_desktop_session-kernel.o:(.bss)
    0 0 20 1 kernel_desktop_session-kernel.o:(.data)

Using Python 3.10 -O, both fixtures previously returned 48 bytes.
The valid fixture still returns 48 and the duplicate fixture now
raises AssertionError. Direct M12.1 acceptance with -O now exits
before reading fixtures or writing proof. Historical VM acceptance
was not rerun and existing reports were not rewritten.

M9, M9.2, M12 and M13 publishers already refuse -O at startup.
This was confirmed by invoking each with -O --help and observing the
guard with exit 1. No publisher mutation or HTTP request was needed.
Other evidence writers and full audit signoff remain open (0 of 8).

### Round 257 - M14 historical acceptance entry points

High severity for evidence integrity. The M14.1 through M14.8
verifiers use assertions as required acceptance gates before writing
passing evidence. In tests/m14/verify8.py the source and artifact
hash comparisons and the 147-task campaign completion gate disappear
under Python -O. The release8 adapter in verify148_final.py also
loses its check that exactly one campaign path is rewritten.

All nine entry points now reject optimized execution before reading
the campaign or writing reports. Reproduced by running each file
directly with Python 3.10 -O. All nine exited 1 with the explicit
optimization error. The M14.8 canonical verifier still provides the
same normal-mode checks to the adapter. Historical acceptance reports
were not regenerated and VM campaigns were not replayed for this
change. Full audit signoff remains 0 of 8 areas.

### Round 258 - M14 publication source and closure evidence

High severity for evidence integrity. Eight M14 closure helpers used
assertions to compare compiled-source digests. Under Python 3.10 -O
all accepted an all-zero SHA-256 for the real Git blob at
tests/m14/close7_scoped.py. The close entry points also used assertions
for their evidence and publication-record immutability checks.

Reproduce by importing verify_inputs_at_commit from close1 through
close4 and close4_scoped through close7_scoped with tests/m14 on
PYTHONPATH. Pass HEAD and a mapping from tests/m14/close7_scoped.py
to its Git blob SHA-256 from git show HEAD:<path>. Repeat with 64
zeroes. Under -O all eight now accept the real digest and reject
the changed one. The explicit Git header checks also remain active.

Invoked close0, close1 through close4, close4_scoped through
close7_scoped, and close148_partial with Python 3.10 -O --help.
All ten exited with the explicit optimization error before
closure work. These tests read local Git data and do not qualify
historical release claims. Full audit signoff remains 0 of 8 areas.

### Round 259 - M12 and M13 acceptance and closure entry points

High severity for evidence integrity. Reviewed milestone entry
points in tests/m12 and tests/m13 with assertion gates and acceptance
or publication reports. For example, the owner-scoped 5,400-second
minimum in tests/m13/verify_stage13.py disappears under Python -O
while its acceptance writer still emits passed=True. The M12 and
M13 close_stage entry points likewise lose prerequisite report
checks in optimized execution.

Added early optimization guards to 33 entry points, following the
existing historical publisher guards. Every changed script was run
under Python 3.10 -O --help and exited with code 1 and the explicit
guard before reaching its evidence workflow. Imported helpers and
normal-mode verification retain their existing entry points. This
round did not replay the historical VM campaigns. Full audit signoff
remains 0 of 8 areas.

### Round 260 - False green in M14.13 pointer-capture host test

High severity for this test's evidence integrity. In
tests/m14/capture1413_host.py:25 the Python assertion was the only
check of the DLL's result before printing PASS. Under Python 3.10
-O, a controlled ctypes.CDLL substitute returning failure case 7
printed PASS and exited zero. The substitute only exercised the
Python result gate and did not model native input.

The runner now raises unconditionally for a nonzero result. The
same injected case exits 1 and reports case 7. A real optimized run
compiled and loaded the host DLL and passed its eleven cases. This
verifies the host harness and the included focus broker logic in
its two-owner fixture. It does not qualify QEMU/VMware guest input
or physical mouse capture. Full audit signoff remains 0 of 8 areas.

### Round 261 - Native Raw Input at a different mouse displacement

The M14.13 input runner accepts a validated development revision
and can require the full source commit. A wrong pin is rejected
before any previous results for that run are removed. A negative
test supplied forty zeroes and confirmed the existing result hash
was unchanged.

A clean QEMU installation from 46ca19fd ran the AMD64 input probe
with --isolation --motion -19 27 under Python 3.10 -O. The actual
app checked the movement carried by GetRawInputData against those
two signed values before emitting its marker. It also checked the
private key queue and observed Ctrl+C, middle-button transitions,
a wheel delta of 120, and seven chord events. No app pages remained
allocated after exit. The probe is purpose-built and this run covers
one QEMU USB profile. Physical input, VMware and broader original-app
qualification remain separate. Full audit signoff is 0 of 8 areas.

[Native input summary](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13crtmode/keyboard-isolation.json)
[Native caller transcript](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13crtmode/keyboard-caller-output.txt)

### Round 262 - Native capture ownership across processes

On the exact stage13crtmode QEMU installation, the optimized input
runner with --capture loaded the purpose-built AMD64 probe in the
installed 7-Zip app environment. Its parent owned pointer capture.
A separate CPL3 child confirmed that GetCapture could not read the
parent window and ReleaseCapture failed with access denied. The
parent retained and then explicitly released capture. Both jobs
exited successfully and the test observed zero retained pages.

The transcript says the probe was mapped as 7zFM.exe. This is the
executable pathname in the disposable fixture, and the mapped bytes
are the scripted capture probe. This run cannot be counted as
original 7-Zip application qualification. The two-AppId input
lifecycle and non-QEMU profiles are separate checks. Full audit
signoff remains 0 of 8 areas.

[Native capture summary](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13crtmode/pointer-capture.json)
[Native capture caller transcript](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13crtmode/pointer-capture-caller.txt)

### Round 263 - Native input after USB mouse removal and reattachment

On the exact stage13crtmode QEMU installation the optimized test
with --isolation --hotplug --motion 17 -24 detached the USB mouse
and added a replacement through QMP. The purpose-built AMD64 guest
probe observed disconnection and reattachment, rejected the stale
device handle, and received the new signed movement, mouse buttons,
wheel and keyboard chords. There were zero retained app pages.
Future input reports record the source commit and fixture scope
to make the provenance clear even when read outside this audit.

The run covers an emulated USB mouse and one app environment.
Full audit signoff remains 0 of 8 areas.

[USB hotplug summary](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13crtmode/keyboard-hotplug.json)
[USB hotplug caller transcript](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13crtmode/keyboard-hotplug-caller.txt)

### Round 264 - Two-AppId input test interrupted before app removal

The optimized stage13crtmode paired run with --isolation --pair
--motion 23 -11 reached successful input checks for app A and app B
before removal. The observer then timed out in choose_product at
control 12200 while attempting to reopen the Installed apps list.
It exited 1 without a passing result. This attempt supplies no proof
of removal or post-reboot behavior.

The retry opens Windows Apps through its ordinary desktop launch
before starting removal, giving that step a known navigation state.
The removal, app B input and restart checks remain required.
Full audit signoff remains 0 of 8 areas.

### Round 265 - Replay observer could execute after a missing rewrite

In tests/m14/replay7.py the expected source anchors were checked by
assertions. Under Python 3.10 -O the replay loader executed an altered
original_window_trace4 module even though its required rewrite
anchors were absent. This is a high-severity evidence-integrity
finding for replay runs because an unadapted observer can silently
execute against a different runtime layout.

The loader now rejects unexpected rewrite anchors explicitly.
The regression probe set replay7.ROOT and DIRECTORY to a temporary
directory containing an original_window_trace4.py with only
ran = True. Before the fix exec_module ran it and exited zero under
-O. After the fix the identical probe raised before executing it.
The legacy replay CLI also retains its stage and closure checks
under optimization. Existing replay receipts were not regenerated.
Full audit signoff remains 0 of 8 areas.

The second paired attempt also exited 1 before removal, this time
waiting for Start search control 42004 after closing the fixture
windows. The next attempt enters the removal phase on a separate
ordinary disk boot. It still checks B both immediately after A is
removed in that session and on a subsequent independent disk boot.
Neither interrupted attempt can be used as post-removal evidence.

### Round 266 - Start launch observer accepted ambiguous and absent launches

In tests/m12/taskbar_observe.py the shared launch helper checked
Start result uniqueness and new-window count only with assertions.
The M14.13 input runner uses this helper. Under optimization the old
helper accepted duplicate matching results and a preexisting window
with an unchanged count. This could misattribute a subsequent
interaction to a launch that never happened.

Executed the old and new launch functions with optimize=1 and
controlled dependencies. A single matching Windows Apps result
with count 0 then 1 passed both. Duplicate matching results and a
count of 1 then 1 passed before and were rejected after the fix.
These are host controls of the observer, with native coverage
tracked separately. Full audit signoff remains 0 of 8 areas.

The third attempt passed all four phases. The probe received input
in both AppIds before removal, in B after removal, and in B after
a separate disk reboot. No app pages remained in any phase. Cold
boots each acquired four permanent Windows entry-stack pages, shown
separately. This qualifies the stated paired QEMU input sequence
with probe binaries, and does not qualify the original applications
as input callers. Full audit signoff remains 0 of 8 areas.

[Two-AppId input lifecycle results](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13crtmode/keyboard-pair.json)

### Round 267 - Independent unmodified Windows sort executable

Partial implementation, medium severity for Windows compatibility.
Unmodified Microsoft sort.exe sorted 137 generated records on Windows.
Its full CRLF output matched the independently sorted byte sequence.
On the clean stage13crtmode QEMU installation the same binary and
input hashes were verified. The guest mapped the file and exited 1
before calling the entry point, with 14 unresolved imports.
The first was msvcrt.dll!_wcsncoll. No guest sorting is evidenced.

Generate the input in Python 3.10 with random.Random(1413267).
Sample 137 distinct integers from range(9000000) and format each as
seven zero-padded decimal digits. Join with CRLF, including a final
CRLF, and save as engacer-sort-seeded.txt. Compare the original
Windows sort output to the same records independently sorted in
ascending lexical order. In the exact-image guest observer use
--observe-startup, --startup-exe, --startup-input and a startup
argument of C:\Program Files\7-Zip\engacer-sort-seeded.txt.
Resolve the missing contracts generically and repeat full-output
and error-path comparisons before qualifying the application.
Full audit signoff remains 0 of 8 areas.

[Independent Windows output verification](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13crtmode/sort-windows-reference.json)
[Guest startup and import diagnostics](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13crtmode/sort-guest-observation.json)
