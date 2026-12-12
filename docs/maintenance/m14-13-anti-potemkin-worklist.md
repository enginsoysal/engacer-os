# M14.13 anti-Potemkin worklist

Review the recorded findings in the order below. Close one before starting
the next. Closure requires the original failure, a repair, a positive check
and a negative check at the appropriate layer. A host test can establish a
Python result gate. Device behavior requires a native guest observation.

The nine initial findings below are closed with the recorded positive and
negative controls. The follow-up sections record the additional confirmed
findings reviewed for this handoff. The handoff decisions are scoped to
the builds and paths in the receipts. The broader audit remains open
across the eight areas listed in its coverage table.

| Order | Confirmed finding | Existing audit rounds | Evidence still to reconcile |
| --- | --- | --- | --- |
| 1 | Optimized private-service test skipped DLL removal and installer preview | 1, 106, 220 | Bind the old skipped actions and the post-fix positive, removal, and readback controls to the exact observer revisions. |
| 2 | IPP host validation could print PASS after a bad byte and native print success omitted metadata | 18, 65â€“70 | Check host mutation and native wrong-title evidence separately. |
| 3 | WDM could report successful requests with invalid completion or dispatch status | 123â€“126, 143 | Verify the before and after reports, exact image identity, unchanged failure output and proper completion. |
| 4 | WGL allowed a second format assignment and VirGL resize could expose uninitialized pixels | 128, 170â€“172 | Verify the old failures and the positive and deliberately wrong-pixel checks. |
| 5 | Optimized registry observer skipped restart and retained-page checks | 219â€“220 | Verify the historical gate test. The M14.3 native baseline manifest was absent, so the current two-AppId route has separate evidence. |
| 6 | SVM observer skipped required checks or left stale success on failed reruns | 222â€“225 | Verify both the runtime observation and the failed-rerun receipt invalidation. |
| 7 | Direct3D cursor and texture queries returned constant values | 231â€“237 | Verify the old guest refusals, allocator delta and compositor pixel evidence separately. |
| 8 | Pointer capture host runner printed PASS when the DLL reported failure | 260, 262 | Verify the host failure gate and native ownership probe evidence within their separate scopes. |
| 9 | Replay loader or Start observer could accept invalid execution under optimization | 265â€“266 | Confirm a valid replay still executes under optimization and that the scoped launch controls cover ambiguous and absent launches. |

Compatible failures have a separate disposition. At the audit baseline,
both original drivers stopped before DriverEntry. The original sort and findstr binaries
stop at unresolved imports. The staged CRT work predates this worklist and
does not count as a repaired false-success finding.

Use the [audit log](anti-potemkin-audit.md) for reproduction and the
[M14.13 criteria](../milestones/m14-13.md) for the eventual handoff. Historical
release gates and unrelated acceptance reports stay in the broader audit.

## Current item

1. Private-service repair observer. The archived optimized positive run
   identifies ISO source fd129b90 and build ae85b3529db395a9dd30811ca008e219.
   Recomputed the archived observer SHA-256 from the Git blob at 975e0611
   and verified an exact match. The report records App A's DLL absent
   before repair and recovered DLL SHA-256
   500db9eb17f3c21b729ba41dd02ecfe1823da05028c7e4ba129084cc74cc364e.
   The original assertion side effect and post-fix rejection of a broken
   repair still need a paired negative check before closing this row.

[Archived positive run](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dalpha/private-services-gpu-reinstall.json)

Item 1 is closed for the private-service observer defect. The negative
control extracted the real old assert statements and the corrected
statements from the two recorded Git blobs, then ran them with
compile optimize levels 0, 1 and 2. A remove operation returning 5
and an installer preview missing its marker both failed on the old
normal-mode observer. The old optimized observer skipped both calls.
The repaired observer executed and rejected both in all three modes.
Its separate absence and digest gates rejected a DLL that was never
removed and a DLL restored with wrong bytes. Valid data passed.
The native reference is the archived positive run above. The
restored DLL digest also matches the checked-in original MSI payload
provenance. The negative controls perturb the observer inputs on the
host. They do not model a modified native repair driver.

[Twenty-one controlled outcomes](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/private-service-repair-observer-controls.json)

Progress on this initial worklist is 1 of 9 rows closed. The next
row is the IPP host validation and native print metadata.

Item 2 is closed for the confirmed IPP observer and print-title
findings. Recompiled the current host encoder and ran the host suite
in normal and optimized mode. Correct expectations produced all three
PASS markers in both modes. Changing only the expected end tag from
0x03 to 0xff in memory exited 1 before any PASS in both modes.

The archived installed QEMU success and wrong-title refusal use the
same ISO, fixture and accepted PDF hashes. Two distinct titles were
received with identical PDF bytes. Changing the second expected title
produced HTTP 400, native exit 107 and host exit 1. This closes the
specific title and observer defects, using a fresh host retest and
archived native controls. Physical printers and original clients are
outside these fixture results.

[IPP host retest and native report reconciliation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/ipps-acceptance-control-reconciliation.json)
[Original host failure and repair](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/ipp-host-optimized-checks.json)
[Native positive](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13jobmeta-ipps-titles.json)
[Native wrong-title refusal](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13jobmeta-ipps-negative-title.json)

Progress on this initial worklist is 2 of 9 rows closed. The next
row is WDM request completion and dispatch status.

Item 3 is closed for the confirmed private WDM software-request defects.
Compiled the original and repaired production gates from 44200c11
and its parent, and confirmed the current gate is unchanged. Eight
host cases demonstrated that mismatched dispatch/completion and
synchronous success marked pending changed from accepted to rejected.
Valid pending requests and matching completions remain accepted by
the gate. Missing or duplicate completions remain rejected.

The archived installed-guest failure logs contain exit 81 for the
wrong buffered result and exit 122 for the original false success.
The repaired native report matches the installed build and ISO
digest, derives 83,554,229 from the actual response to input
41,777,114, and reports zero retained pages. The guest probe also
checks zero bytes and unchanged output on invalid completion.
The fresh host check covers only the extracted decision gate.
Original WinUSB still stops before DriverEntry.

[Host cases and native evidence reconciliation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/wdm-completion-control-reconciliation.json)
[Repaired native guest report](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13irp-wdm.json)

Progress on this initial worklist is 3 of 9 rows closed. The next
row is WGL format assignment and VirGL resize initialization.

Item 4 is closed for the confirmed duplicate-format and resize
initialization defects. The extracted old and current production WGL
functions were compiled in separate host DLLs. Both accept the first
DC on a window and independent offscreen DCs. The old implementation
also accepted a second DC setting the same window's format. Current
code rejects that duplicate. The archived pre-fix guest failed at
the matching check with exit 109, while the paired post-fix install
and WGL report passed.

The archived resize run shows two resizes, 87,162 matching visible
pixels and zero retained pages. Reconstructed the wrong-color variant
from its base Git blob and exactly matched the recorded mutated
source hash. Its own matching ISO installed before its guest rejected
the initial pixel with exit 106. Native runs were checked against
their archived test records. The new host run covers format ownership
only. Original applications and physical GPUs remain separate.

[Host recheck and archived control reconciliation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/wgl-virgl-control-reconciliation.json)
[Repaired resize result](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13gpurz-wgl.json)
[Wrong-color native failure](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13gpubad-negative.json)

Progress on this initial worklist is 4 of 9 rows closed. The next
row is the optimized registry observer.

Item 5 is closed for the historical registry observer defect.
Executed the old assertions and the current checks for build
identity, normal completion marker, restart marker, and zero
retained pages in Python optimization levels 0, 1 and 2. All 48
positive and negative outcomes matched. The old optimized code
accepted invalid input in each group. The repaired checks rejected
every invalid input and still accepted each valid input.

This verifies the evidence gate itself. The unavailable matching
M14.3 baseline manifest prevented a historical guest replay.
The separately recorded M14.13 A/B lifecycle is not a substitute
for a native replay of that historical image.

[All four observer gates](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/registry143-all-observer-controls.json)
[Original restart control](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/registry143-check-optimization.json)

Progress on this initial worklist is 5 of 9 rows closed. The next
row is the SVM observer and stale success receipt.

Item 6 is closed for the confirmed SVM observer defects. A further
preflight gap was reproduced in the same observer: a matching build ID
with different ISO bytes could reach the clone step. The observer now
compares the installed baseline digest, manifest digest and ISO bytes.

Executed the historical and current main preflight under optimization
using disposable fixture paths. The original left stale passing proof
when its manifest was absent, and reached clone with altered ISO bytes.
The current observer removed the stale result in both cases and
rejected the altered image before clone. Exact media reached clone
after clearing the old result. These host cases deliberately stop
before boot. The archived QEMU transcripts independently record HLT,
the correct nested result, port and MSR exits, a page fault at 0x1000,
and interrupt return. The disabled-SVM log reports unavailable. Both
profiles reported zero retained guest pages. These are QEMU observations.

[SVM observer controls](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/svm-observer-media-and-stale-controls.json)
[Archived QEMU results](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/svm1413-whp-results.json)

Progress on this initial worklist is 6 of 9 rows closed. The next
row is the Direct3D cursor and texture memory queries.

Item 7 is closed for the confirmed constant cursor and texture-budget
responses. Verified the current vtable routes the relevant methods
to the cursor broker and the software allocator estimate. The old
cursor probe failed at setup with exit 138. The repaired QEMU cursor
capture passed the current full-frame pixel verifier under Python
optimization with 256 visible magenta pixels and zero when hidden.
Changing one pixel and updating its capture hash was rejected by the
pixel check. The archived before/after-exit owned image count was zero.

The exact same texture-budget executable failed on the old ISO with
exit 130 and passed on the repaired ISO. Its success marker is gated
on the software allocation estimate dropping by 4 MiB during texture
allocation and recovering after release. Both repaired results match
the installed QEMU baseline identity. The fresh check verified saved
captures and reports. The software amount is an allocator estimate,
and the cursor result covers the tested 32x32 graphics profile.

[Cursor and texture control reconciliation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/d3d9-cursor-budget-control-reconciliation.json)
[Native texture budget probe](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13cursor/texture-memory-regression.json)

Progress on this initial worklist is 7 of 9 rows closed. The next
row is the pointer capture host failure gate.

Item 8 is closed for the capture host false green. A disposable C
fixture changed only the first expected capture owner from 257 to
258. The DLL built from that fixture returned case 1 with the real
focus broker code. The old runner rejected it normally but printed
PASS and exited zero under optimization. The current optimized runner
reported case 1 and exited 1. Its genuine unmodified DLL still passed
all eleven cases. Four real DLL runs matched the expected outcomes.

The archived installed QEMU capture job matches its compact build and
ISO, has the separate cross-process caller marker and recorded zero
retained pages. The archived caller is a probe placed in the installed
app environment, distinct from an original third-party application.

[Real DLL mutation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/pointer-capture-host-mutation.json)
[Archived QEMU capture ownership](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13crtmode/pointer-capture.json)

Progress on this initial worklist is 8 of 9 rows closed. The next
row is the replay loader and Start launch observer.

Item 9 is closed for the confirmed replay and Start observer defects.
The real canonical window observer loads and enumerates an empty
128-slot table through the repaired replay adapter under optimization.
The adapter rejects a source missing its rewrite anchors before
executing the module. Its emitted window table check is now explicit
as well. The old generated assert vanished under optimization and
let a short table reach struct.unpack. A malformed table now stops
with a clear layout failure before the pointer read. Media-dependent
imports were controlled in the host probe because the historical
stage7 kernel map is not present.

The real Start observer launch function was extracted for three
controlled cases. The optimized old function accepted duplicate
matches and an unchanged window count. The current function rejects
both and accepts a unique result that opens exactly one new window.

[Replay and Start controls](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/replay-and-start-observer-controls.json)

Progress on this initial worklist is 9 of 9 rows closed. The
M14.13 handoff still requires reviewing the mandatory acceptance
criteria against their original-caller, device and deployment evidence.
This worklist alone does not close the milestone or the wider audit.

## Handoff to M14.13 implementation

The nine confirmed findings in the initial acceptance-related worklist
have closed with scoped controls. The wider repository audit remains
open. The M14.13 development evidence covers several distinct builds.
None of those builds constitutes final stage acceptance.

| Mandatory acceptance | Verified development evidence | Remaining work |
| --- | --- | --- |
| Original caller delivers actual graphics, compute, media, input or device work | Original Bubbles draws animated pixels in QEMU using software Direct3D. VirGL compute, input, HDA and IPPS fixture clients observe real device or endpoint results. | Qualify original callers for the remaining device capabilities on declared profiles. Measure original graphics fidelity and performance and distinguish software and hardware acceleration. |
| Two apps share the device with separate ownership through remove, fault and update | Private-service VirGL repair, removal and reinstall preserved the peer context. Native input, HDA and IPPS fixtures demonstrated separate AppIds and survived removal or reboot in their recorded cases. | Exercise actual update and app fault while the peer continues device work, including original callers where required. Check ownership and private component hashes before and after each operation. |
| Reset, removal, timeout, failed allocation, cancellation and privilege enforcement | QEMU USB detach/reattach rejected old handles. VirGL, WDM and media fixtures cover selected failure, cancellation and teardown paths. Unsigned boot and tampered payload refusal were verified on enrolled QEMU. | Run the complete fault matrix for the supported device profiles, including native platform-driver protection and fault-time resource recovery. |
| Concurrent and exclusive resource arbitration | Two independent VirGL contexts and an exclusive HDA stream were observed. IPPS endpoint and owner isolation were tested. | Verify applicable arbitration outcomes with the final candidate and required original callers. |
| Privileged and global driver contracts | WDM software fixtures exercise buffered and pending requests, completion, cancellation and teardown. Original WinUSB now completes QEMU USB transfers through the unmodified Windows DLL and driver. Original HIDCLASS and its dependencies map, and its DriverEntry executes successfully on a later QEMU build. | Qualify original HID device enumeration, report I/O and removal, plus USB Audio 2.0 and NVMe behavior against controlled devices. A resolved import or successful DriverEntry alone is insufficient. |
| Device profiles and measured cost | Individual development reports contain fault cleanup, retained page, DMA and operation observations on specific profiles. | Measure attributable CPU, RAM, VRAM, DMA, latency, I/O and idle costs for each final profile, including physical hardware. |
| Exact release and publication | Multiple development ISOs have independent QEMU and VMware installation and disk-boot proof. Owner-enrolled Secure Boot is verified on QEMU. | Build one clean final candidate, rerun the scoped matrix in QEMU, VMware and on declared physical hardware, then publish its hashes, ISO, results, English manuals and website. Factory-trust Secure Boot and the physical Dell remain unverified. |

Use the [app ownership contract](../architecture/windows-app-environments.md)
throughout. Continue in order with the device/driver ownership and
contract baseline, followed by device mediation, arbitration, original
operations, per-app teardown and exact release acceptance. The first
concrete driver boundary is WinUSB's critical-region contract. The
original WinUSB run hit KeLeaveCriticalRegion before DriverEntry. Derive
matched enter/leave, thread ownership and delivery semantics before
adding an export. Then use the original binary to confirm its next
boundary and ultimately a completed owned transfer and cancellation.

[Original WinUSB refusal](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dalpha/wdm-winusb-scope-retest.json)
[Original HID class refusal](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dalpha/wdm-hid-scope-retest.json)
[Independent app lifecycle](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13d3dalpha/private-services-gpu-reinstall.json)
[Paired native input](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13crtmode/keyboard-pair.json)

### WinUSB critical-region prerequisite

The developer-host System32/drivers/winusb.sys SHA-256 matches
the x64 reference and native refusal receipt
(3893c030728f73b429dcdafb791563623fdcf87678232a8dc373420dd6c6aef7).
It imports both KeEnterCriticalRegion and KeLeaveCriticalRegion,
as well as WDF binding, USBD descriptor and device-object services.
The first unresolved import is a diagnostic ordering result.

Microsoft defines a recursively entered, thread-local critical
region. Each enter has a matching leave. User APCs and normal
kernel APCs defer while inside. Special kernel APCs remain
eligible. The last leave re-enables eligible delivery.

Current Engacer has real user APC queueing and delivery at alertable
wait/sleep points. See kernel/windows8/process.c for queueing, waking
and dequeueing, kernel/windows8/sync142.inc for wait readiness, and
user/windows8/sync142.inc for protected dispatch. The private WDM
worker/cancellation callbacks in user/windows8/loader141.inc are
separate. No existing normal/special kernel APC delivery path or
critical-region depth crosses those boundaries. A work item is not
a kernel APC and a depth counter alone cannot supply this contract.

Implementation sequence for this dependency:

1. Associate nesting depth with the scheduler thread and its
   lifetime. Make the same depth authoritative at alertable wait,
   sleep, wake and dequeue, rather than maintaining a driver-local
   shadow. Exercise two threads, nesting and teardown.
2. Model normal and special kernel APC eligibility separately, and
   deliver eligible pending callbacks on the owning thread in the
   appropriate execution context. Verify a normal callback remains
   pending through the first of two leaves, that it runs once after
   the final leave, and that eligible special callbacks still run.
3. Expose both driver imports once those conditions can be tested
   through the normal admitted driver path. Verify the untouched
   WinUSB image again and retain the separate WDF/USB binding and
   real owned transfer gates.

This checkpoint establishes the dependency and its negative test.
No critical-region export has been admitted in this checkpoint.

[Microsoft critical-region contract](https://learn.microsoft.com/en-us/windows-hardware/drivers/kernel/critical-regions-and-guarded-regions)
[Microsoft KeEnterCriticalRegion](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/wdm/nf-wdm-keentercriticalregion)
[Checked driver imports](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/M14/13/development/windows-device-driver-imports.json)

The first scheduler checkpoint is 72a9aae7. It adds per-thread nesting
and uses the same user APC eligibility predicate for wakeup, dequeue,
sleep and wait readiness. The internal process operation acts only on
the calling thread and rejects underflow and overflow. No WDM entry
point is exposed. Eight host checks on the compiled production helpers
passed. The x64 probe dispatched on the old stage13crtmode guest and
exited 207 at the first recursive-enter check. The new clean
stage13apc build and positive native probe are running.

[Host state controls](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/apc-region-host-gates.json)
[Old-image negative control](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13crtmode/critical-region-before.json)

The stage13apc image from 72a9aae7 installed and booted twice from
disk without installer media. The exact x64 binary rejected on the
previous ISO now exited zero with M14_CRITICAL_REGION_USER_APC_PASS.
The runtime trace shows the sibling queue and dequeue while the
primary APC was still pending, then one primary dequeue. The probe
checks that the first leave does not deliver the primary APC, final
leave followed by an alertable wait does deliver it once, and an
unmatched leave is rejected. This completes the native user-APC
checkpoint. Normal and special kernel APC delivery and the WinUSB
driver imports remain open.

[Clean QEMU installation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13apc/qemu-compact.json)
[Native thread and callback proof](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13apc/critical-region-native.json)

The additional native probe queues an APC from the primary thread while
the recipient is in a critical region and is already blocked on a real
alertable event wait. On stage13apc the queue trace confirms OBJECT
state with alertable enabled. The event, rather than APC delivery,
completes the blocked wait. After leaving the region the recipient's
next alertable sleep delivers the callback once. This verifies the
queue-to-wakeup and object-wait routes on the same recorded ISO.

[Native alertable wait and cross-thread queue](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13apc/critical-region-alertable-wait.json)

The native scheduler now has a bounded kernel-owned callback queue
keyed by process, thread token and generation. At the ready-thread
boundary a critical region defers normal callbacks while allowing
special callbacks behind them to run. The extracted production queue
and dispatcher passed ownership, nesting, ordering, exactly-once and
capacity checks. Removing the normal deferral condition caused the
fixture to fail at case 3. The full kernel translation unit passed a
warning-clean syntax check.

This is a ready-thread checkpoint for trusted native kernel clients.
The callback API is not exposed to CPL3 drivers. It still needs
native queue delivery evidence, wait-time kernel APC semantics and
the private WDM callback bridge before WinUSB imports can be offered.

[Kernel APC queue positive and mutation controls](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/apc-region-kernel-queue-host.json)

Reproduce native queue observation in a disposable checkout of
226ac62d by applying tests/m14/kernel_apc1413_native_fixture.patch
and committing only that change. Build stage13kapct using the
standard M14.13 development distro. Install it with native1.py
--stage 13 --image-revision stage13kapct --profile compact.
Compile tests/m14/critical_region1413_probe.c as a freestanding
AMD64 Windows executable linked with kernel32.lib. Invoke
original_sqldiff_audit.py with --revision stage13kapct, the
full fixture source commit as --source-commit, --startup-exe
and --observe-startup. Then pass the JSON report to
kernel_apc1413_verify.py. The observer alone records guest behavior
and its process exit code does not establish a successful guest.
The trace verifier checks a successful guest plus one special
callback at positive depth and one normal callback at zero depth
for each exercised thread. The clean stage13kapc build omits the
test producer.

The clean stage13kapc image installed and booted twice, and the same
user APC regression passed. The separately instrumented stage13kapct
image exposed a kernel callback defect. The second thread ran the
special callback inside its region, left the region and exited before
another scheduler turn. The pending normal callback was never delivered.
The guest executable itself exited zero. The independent trace verifier
rejected the missing callback.

The repair dispatches eligible native kernel callbacks at the final
successful leave, before resuming the user thread. Inner and invalid
leaves still keep the existing behavior. The full compilation-unit
syntax check passed. The native fixture must now be rebuilt and retested.

[Clean boot proof](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13kapc/qemu-compact.json)
[Uninstrumented user APC regression](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13kapc/user-apc-regression.json)
[Native early-exit failure](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13kapct/early-exit-before.json)

The current test patch applies to 121d9869 and was built as
stage13kapcf from detached test commit 7c5e5802. The earlier
stage13kapct receipt remains the negative control. Use the same
probe binary for both images and run kernel_apc1413_verify.py
against both reports.

The corrected stage13kapcf fixture image installed and started twice
without install media. The exact x64 test binary used for the earlier
failure exited 0 on both images. Only the corrected guest passes the
independent sequence check. On each thread a special callback ran at
positive depth and a normal callback ran once at zero depth. The second
thread's normal callback appears after final leave and before its user
APC dequeue and exit path. This verifies ready-thread and final-leave
delivery for trusted native kernel callbacks. WinUSB driver admission
and delivery to its private driver routines remain separate.

[Corrected native trace](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13kapcf/kernel-apc-native.json)
[Independent callback sequence result](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13kapcf/kernel-apc-verified.json)

The blocked-thread scheduler change is cd2c0ae6. A sleeping or
object-waiting thread with eligible kernel work makes the scheduler
runnable for callback service. The pump runs that callback with the
target thread selected and preserves the wait state. The updated
native probe leaves the event unsignaled after posting to the blocked
thread, so callback delivery can be observed independently of a later
event signal. The isolated blocked fixture patch is based on cd2c0ae6.
It adds a special native callback when the test sends a user APC to
the blocked recipient. Its image is stage13kapcw from a8308831.

The verifier's --require-blocked mode rejects missing delivery and
callbacks first seen after the thread becomes ready. Those negative
controls passed using controlled trace changes. The ISO and real
blocked-state callback result are still pending.

The stage13kapcw fixture ISO installed and started twice from disk.
The independent verifier accepted its guest trace. The special native
callback ran with the target still in OBJECT state, after the alertable
queue operation and before the event released that wait. Normal
delivery followed the final leave. A separate host check on the real
waiting dispatcher preserved the controlled target's wait token and
state, restored the original thread selection, and rejected a mutation
that marks the target ready before delivery.

This qualifies the blocked-wait scheduler route in this QEMU native
fixture. The private WDM imports and original WinUSB are still open.

[Blocked guest proof](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13kapcw/kernel-apc-verified.json)
[Blocked dispatcher mutation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/apc-region-blocked-dispatch-host.json)

The WDM bridge in 442f479e binds enter, leave and the APC-disabled
query to the same scheduler-thread state. The DriverEntry regression
requires disabled state across nested entry and the inner leave, and
enabled state after the outer leave.

The old installed stage13kapcw image rejected the new WDM driver at
ntoskrnl.exe!KeAreApcsDisabled. The spawned caller exited 81, the host
runner exited 1, and no success report existed. The driver image
hash was b74b6873eaeac391a8add9df9a63e54994ff0de0e1160cb89e1b7cce199779ca.
This is the negative control for the WDM import path. The clean repair
image and unmodified WinUSB comparison remain in progress.

[Old WDM guest failure](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13kapcw/wdm-critical-region-before.log)

The clean stage13wdmcr ISO from 442f479e installed in QEMU and
started twice without installer media. The installed WDM test driver
passed its nested critical-region checks in DriverEntry and completed
its buffered request and cancellation tests with zero retained pages.
This time the unmodified WinUSB continued import resolution beyond
KeLeaveCriticalRegion. It stopped before DriverEntry at
ntoskrnl.exe!ObfDereferenceObject. Its source SHA-256 remains identical
to the recorded Windows reference. WinUSB device operation is open.

The earlier negative run and this positive run used the same fixture
source but have different linked driver hashes. An additional old-ISO
control reuses the exact positive driver bytes and is in progress.

[Installed WDM and WinUSB observations](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdmcr/wdm-critical-region-winusb.json)
[Guest caller output](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdmcr/wdm-caller-output.txt)

The exact positive driver image
b04213a1c2b80aa9db24999637840ec29acb4e65ca145087b2081b8abfb3a4fc
was injected unchanged into the old stage13kapcw installed disk.
The old loader refused ntoskrnl.exe!KeAreApcsDisabled, the caller
exited 81, and no success report existed. The identical mapped
driver fingerprint 1764192727 is visible in both guest outputs.
This completes the exact-driver before/after comparison.

[Exact-driver negative serial result](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13kapcw/wdm-critical-region-exact-before.log)

### WinUSB device object lifetime prerequisite

Microsoft's lifetime contract pairs references returned by
IoGetAttachedDeviceReference and IoGetLowerDeviceObject with
ObDereferenceObject. Engacer's private WDM path currently creates
one device object on the control-call stack. It loads the driver,
dispatches a request, joins any worker, calls DriverUnload and releases
the image within that call. It has no reference bookkeeping or lower
device attached to that object.

The first supported reference scope will therefore be the existing
owned single-device topology. Track references independently of the
driver-writable DEVICE_OBJECT bytes, reject unknown objects and an
unmatched release, and preserve the object until outstanding references
are drained or the private process is torn down. Verify the root return
with no attached devices and no lower result for that topology. A real
attached stack is still needed for the eventual original WinUSB
transfer. Do not equate resolving ObfDereferenceObject with
implementing that stack.

[Microsoft object lifetime contract](https://learn.microsoft.com/en-us/windows-hardware/drivers/kernel/life-cycle-of-an-object)
[Microsoft attached device reference contract](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/wdm/nf-wdm-iogetattacheddevicereference)

The private device reference implementation is 0e1c9e0a.
Five extracted host controls exercised balanced references, refusal
of an unmatched release, a foreign address, counter overflow and
new acquisition during close. The stage13wdmref native positive
test uses --driver --critical-region --device-references
--reference-driver winusb. The same image's negative run also uses
--retain-device-reference but omits the original-driver comparison.
It must report the outstanding reference before unload and leave no
passing result. QEMU results remain pending at this checkpoint.

[Private device reference controls](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/wdm-device-reference-host.json)

The clean stage13wdmref ISO from 0e1c9e0a installed and booted
twice. The normal WDM driver balanced both object references, observed
the expected single-device topology, and completed its actual buffered
request and cancellation regression with zero retained app pages.
The negative fixture leaves one reference open on the same installed
baseline. Its guest stopped with "Private WDM device still referenced
before unload" and left no passing report. The SHA-256 of the untouched
WinUSB binary matches the earlier runs. It now resolves the tested
reference exports and stops before DriverEntry at
ntoskrnl.exe!IoGetDevicePropertyData. No USB transfer is yet evidenced.

[Native device reference result and WinUSB refusal](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdmref/wdm-device-references-winusb.json)
[Retained reference failure diagnostic](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdmref/retained-reference-diagnostic.txt)

### WinUSB device-property dependency

`pe8_driver_control1413` constructs a request-local device object in
`user/windows8/loader141.inc`. The loader receives an installed driver path
and a buffered control request. There is no physical USB device associated
with that object. The xHCI driver reads a device descriptor in
`kernel/usb/xhci.c` during enumeration and reuses the transfer buffer for the
configuration descriptor. The current path therefore cannot supply an
authoritative Windows device property for that object.

The next dependency is associating an admitted private driver session with
an explicitly selected native USB interface and its live device generation.
Verify that association against two interfaces and that the old association
fails after unplug and reattach. A fixture should then compare properties
read through the associated object to the enumerated device, exercise size
queries, and reject unknown keys and stale objects. Keep the original WinUSB
binary comparison as a separate test. Resolving the property import alone
does not establish the owned transfer, cancellation or stale-generation
behavior required by the milestone.

[WDK device-property query contract](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/wdm/nf-wdm-iogetdevicepropertydata)

The xHCI descriptor snapshot in cadff553 retains the vendor, product and
revision from enumeration before the transfer buffer is reused. The existing
Raw Input listing now uses the snapshot's device generation. A clean
stage13usbprop QEMU installation booted twice without installation media.
On the same ISO, the purpose-built AMD64 probe observed both keyboard and
mouse, rejected the old mouse handle after unplug and after reconnect,
used the replacement, and continued to receive keyboard input. QEMU
motion (7, -3) reached the caller as supplied. The caller log uses the
installed fixture's 7zFM.exe name, and the report identifies the actual
probe binary by SHA-256. No third-party execution claim follows from
the fixture name. This run covers native input and generation behavior.
Descriptor value readback and exclusive driver-session binding remain open.

[Clean installation and boots](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13usbprop/compact.json)
[Native hotplug report](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13usbprop/keyboard-hotplug.json)
[Guest probe output](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13usbprop/caller-output.txt)

### Additional finding from the hotplug run

The guest loader messages called the purpose-built input probe an
"original Windows executable" despite the test runner compiling the probe
and installing it in the fixture's executable slot. This is a misleading
provenance diagnostic. The same wording was emitted for arbitrary mapped PE
images. The loader itself has no matching vendor-binary provenance check.

Commit a5725360 changes both messages to identify the PE mapping and
Windows entry dispatch. The load and dispatch operations are unchanged.
Existing observer checks recognize the legacy wording for older media.
The SQLDiff observer continues to compare the expected size and
fingerprint before associating the result with its externally pinned
binary. The new hotplug observer option --require-neutral-pe-log rejects
the old guest transcript, a transcript containing both old and new claims,
and transcripts missing the expected dispatch or mapped image. The
optimized observer accepted a neutral synthetic transcript.

The clean stage13pelog build from a5725360 installed and booted twice
without installation media. The command
`py -3.10 -O tests/m14/keyboard1413_native.py --image-revision stage13pelog --source-commit a572536091a3510678b0cbff38f9678b98cd9faa --isolation --hotplug --motion 7 -3 --require-neutral-pe-log`
ran the same probe bytes as the old build, with fixture SHA-256
3578d670ecd754b40d1ba45d44adf12a9542dfc818f8a65df46021fb7a5393ed.
The installed guest printed both neutral messages, completed the
input and removal checks, and retained zero app pages. The old
provenance diagnostic finding is closed. This result proves the
fixture launched and handled input on that ISO.

[Clean installation and boots](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13pelog/compact.json)
[Native hotplug report](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13pelog/keyboard-hotplug.json)
[Corrected guest probe output](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13pelog/caller-output.txt)

### Input rerun could retain a stale passing receipt

The hotplug runner removed its previous results.json after validating the
requested source commit, manifest and ISO digest. Under optimization an
invalid preflight correctly raised an error while the prior passing
receipt remained on disk. A consumer of the receipt could mistake the
old success for a result of the current attempt.

Commit 84e614de invalidates the previous receipt as soon as the output path
is derived. Extracted preflight checks from before and after the edit were
run under Python optimization against four disposable inputs. A wrong
commit, missing manifest and wrong digest failed in both versions. All
three left a stale receipt before the edit and none did after it. Exact
media passed preflight and removed the old receipt in both versions.
On the existing clean stage13pelog ISO, the actual optimized runner
rejected an all-zero requested source commit with exit 1 and removed
the seeded passing receipt. Repeating the test with the ISO's actual
source commit exited 0 after QEMU completed the input and hotplug checks.
The newly generated report matched the first positive change's report
byte for byte in the Windows workspace. This finding is closed at the
input observer boundary.

[Input rerun control](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13pelog/stale-receipt-control.json)

### Kernel USB interface identity session

Commit 16f9a67b opens a read-only session for an explicitly selected
live USB input interface. It checks the current app installation, the
Raw Input handle's process, slot and USB generation, then returns a
separate session token. Queries revalidate the USB generation. Closing
the session or replacing it after detach prevents reuse of the old
token. The kernel returns the actual vendor, product, device revision,
interface number and HID boot protocol observed at enumeration.

The clean stage13usbif ISO installed in QEMU and booted twice without
installation media. The command
`py -3.10 -O tests/m14/keyboard1413_native.py --image-revision stage13usbif --source-commit 16f9a67b0e7e42ab24b96808fb59c3d2187be7c6 --isolation --hotplug --motion 7 -3 --usb-interface --require-neutral-pe-log`
checked both HID protocols and compared descriptor values to the QEMU
device definitions. It rejected foreign tokens, short output and a
second live bind. It also checked that detach invalidated the session,
reconnect kept the old tokens invalid and a fresh session queried the
replacement. The probe completed ordinary input operations with zero
retained app pages. The Windows driver loader still has to attach the
kernel-backed session to a real device object and implement the typed
property call and USB transfer path.

[QEMU USB HID descriptors](https://github.com/qemu/qemu/blob/master/hw/usb/dev-hid.c)
[Clean installation and boots](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13usbif/compact.json)
[Native probe report](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13usbif/usb-interface-hotplug.json)
[Guest descriptor and generation observations](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13usbif/caller-output.txt)

### WDM USB hardware-ID query

Commit a13d364c attaches a lower device object when the caller has
explicitly selected a live kernel USB identity session before private
driver loading. The upper driver object and lower bus object have
separate reference counts. IoGetDevicePropertyData rechecks the
kernel session and generates the single-interface USB HardwareIds
string list from the device descriptor. The query requires the lower
object and refuses unknown keys. Composite USB identifiers remain
outside this implementation. Build correction 545e1584 uses a C UTF-16
literal for the ELF runtime and adds exact source-commit validation to
the native observer. A temporary host DLL compiled the exact property
function with substituted kernel calls. It matched independently
formatted output and required lengths for 64 seeded descriptor triples
and refused the composite case. This checks encoding and sizing only.

The clean stage13wdmprop ISO installed and booted twice without media.
On the installed image,
`py -3.10 -O tests/m14/file_control1413_native.py --image-revision stage13wdmprop --source-commit 545e15846a504f89dcf8f99cc3fa12a0a525a547 --driver --usb-properties --reference-driver winusb`
verified the returned type, USB hardware IDs, required length,
reserved-flag refusal, wrong-object refusal, unknown-key refusal and
balanced references. The probe first verified failure without a USB
selection and then completed buffered and cancellation requests with
zero retained pages.

On the same ISO, a disposable fixture changed only the two expected
VID strings from 0627 to 0628. Without the reference-driver comparison,
the guest exited 81 and the host exited 1 without a passing receipt or
property success marker. The disposable fixture edit was restored.

The original WinUSB SHA-256 matched the earlier comparison.
Its first unresolved import moved to
`ntoskrnl.exe!IoSetDeviceInterfacePropertyData`. It still rejects before
DriverEntry. The next dependency is a genuine registered device
interface and interface-property store with an owned symbolic link
and removal lifetime. USB request transfer remains open.

[WDK property query contract](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/wdm/nf-wdm-iogetdevicepropertydata)
[Windows single-interface USB identifiers](https://learn.microsoft.com/en-us/windows-hardware/drivers/install/standard-usb-identifiers)
[Clean installation and boots](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdmprop/compact.json)
[Native property result and original WinUSB comparison](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdmprop/wdm-usb-properties-winusb.json)
[Wrong hardware ID control](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdmprop/wrong-hardware-id.json)

### Device instance identity for interface registration

The WDK interface registration distinguishes a persistent registered
instance from the currently attached device generation. A slot number
or a vendor/product pair alone cannot identify that instance. Commit
e18333ce extends the live HID interface observation with the xHCI
controller and physical route and with the USB serial read from string
descriptors. The serial query validates the descriptor type, length
and selected language. Missing or invalid serial data remains absent.

The clean stage13usbser ISO installed and booted twice without media.
The QEMU harness supplied three distinct serials based on seed 295774.
The guest matched all UTF-16 units for the keyboard, initial mouse and
replacement mouse, observed root-port information and verified that
the old connection could not query the replacement. An extracted host
test of the actual descriptor routine observed preserved non-ASCII
UTF-16 and refusal of seven malformed, missing or failed descriptor
cases using a control-transfer adapter. That check does not exercise
physical hardware. The WDM hardware-ID probe also passed again on the
same ISO, including the buffered/cancellation checks, and unmodified
WinUSB still stopped at IoSetDeviceInterfacePropertyData. The widened snapshot is available as input for
future interface registrations. Persistent registration, symbolic-link
resolution and the property store still need implementation.

[WDK interface registration contract](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/wdm/nf-wdm-ioregisterdeviceinterface)
[WDK interface property flags](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/wdm/nf-wdm-iosetdeviceinterfacepropertydata)
[QEMU USB serial descriptor generation](https://github.com/qemu/qemu/blob/master/hw/usb/desc.c)
[Clean installation and boots](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13usbser/compact.json)
[Native USB serial and hotplug report](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13usbser/usb-serial-hotplug.json)
[Guest probe output](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13usbser/caller-output.txt)
[WDM property regression and WinUSB blocker](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13usbser/wdm-usb-properties-winusb.json)

### Registered USB interface properties

Commit a4cc0d05 implements registration against the live USB PDO and
resolves properties against the resulting counted symbolic-link name.
The registration key is derived from the app installation, the
observed USB identity and the requested class GUID. The existing app
registry stores the registration and persistent typed properties.
A bounded in-memory overlay handles volatile values for the active
private driver invocation. Updating a property copies the caller's
data. Reading or modifying a property revalidates the backing session.
Driver teardown clears live link registrations and volatile values.

The clean stage13wdmif ISO installed and booted twice without media.
On the installed image the fixture wrote a generated value, re-registered
and read it after a driver unload, checked volatile overlay and deletion,
then removed the persistent value. It also checked malformed link refusal,
output sizing and type. The original WinUSB SHA-256 remained unchanged.
The first unresolved import moved to `ntoskrnl.exe!_wcsnicmp`, still
before DriverEntry. Windows device-path open, interface enable/disable
and physical transfers remain open.

On the same exact ISO, observer commit 0f6b1b6a used
`py -3.10 -O tests/m14/file_control1413_native.py --image-revision stage13wdmif --source-commit a4cc0d05784435db1297a8ea180c1099107dcac0 --driver --usb-properties --interface-properties --interface-reboot --reference-driver winusb`.
The writer saved a second generated value. After the guest stopped, the
runner replaced only the caller executable on the installed disk and
booted without the ISO. The reader did not write the target property
before querying it. It matched the saved value, deleted it and retained
zero app pages. A disposable negative run altered only the writer's
value, leaving the reader expectation intact. The writer reported a
completed save, the reader exited 153, and the host exited 1 without a
passing receipt. The source edit was restored.

[Clean installation and boots](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdmif/compact.json)
[Native interface-property results and original WinUSB refusal](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdmif/wdm-interface-properties-winusb.json)
[Guest probe output](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdmif/caller-output.txt)
[Persistent property read after boot](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdmif/interface-reboot.json)
[Reader guest output](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdmif/reboot-reader-output.txt)
[Wrong persisted value control](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdmif/wrong-reboot-value.json)

### Kernel bounded wide-string comparison

The local Windows 10.0.26100.9711 kernel exports _wcsnicmp at
RVA 0x5001c0. Static inspection identified ASCII uppercase folding,
bounded UTF-16 code-unit reads, termination at NUL, and the difference
between the first unequal folded code units. Commit 56561530
implements those semantics in the private ntoskrnl export table.
The host test compiled the production function body and compared
it to Windows ntdll's equivalent export. All 65,536 individual
UTF-16 code units compared against 'A', 4,096 seeded bounded strings
and a zero-count null-pointer call returned exactly the reference
values. This test is a host comparison, not a WinUSB load result.

The clean stage13wdmcmp installation booted twice without its ISO.
The WDM probe called the import with bounded nonterminated buffers,
an embedded NUL, non-ASCII values and signed ordering checks. The
same guest run repeated USB device and interface property tests and
reported zero retained pages. Reproduce with
`py -3.10 -O tests/m14/file_control1413_native.py --image-revision stage13wdmcmp --source-commit 56561530a69fe7683d02a72c682fcb085c8f97e6 --driver --wcsnicmp --usb-properties --interface-properties --reference-driver winusb`.
The original WinUSB SHA-256 matched the earlier runs. It now stops
at `ntoskrnl.exe!KeAcquireSpinLockRaiseToDpc` before DriverEntry.
That dependency requires actual lock exclusion plus the private
driver scheduler's dispatch-level rules. Native hardware interrupt
priority and device mediation remain kernel responsibilities.

[Microsoft bounded comparison reference](https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/strnicmp-wcsnicmp-mbsnicmp-strnicmp-l-wcsnicmp-l-mbsnicmp-l?view=msvc-170)
[Windows comparison inputs and reference hashes](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdmcmp/wcsnicmp-host-reference.json)
[Clean installation and boots](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdmcmp/compact.json)
[Native comparison and original WinUSB refusal](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdmcmp/wcsnicmp-winusb.json)

### Private dispatch-level spin locks

Commit c77b85c4 implements the executive spin-lock trio with kernel-owned
thread state and caller-resident lock storage. The private Windows
scheduler uses one CPU. While a thread holds a lock, it defers Windows
thread switching and APC delivery and refuses blocking syscalls.
Nested acquisitions track their addresses and require LIFO release with
the recorded prior level. A timer watchdog terminates a stuck private
process, and a CPU exception while elevated terminates that process.
The host hardware interrupt priority stays under native kernel control.

The clean stage13wdmspin ISO installed in QEMU and booted twice without
media. The native fixture checked nested acquisition, current and
restored levels, retained lock state, and rejection of sleep, recursive
acquisition and out-of-order release. The same run passed the critical
region and CRT regression and left zero app pages. An extracted host
test of the kernel handler covered 35 transitions with a synthetic
page table, including an exhausted depth budget and APC-dispatch hook
invocation only after final release.

On the same installed ISO, the independent `--invalid-spin-release`
run supplied the wrong saved level to the imported release routine.
The guest logged "Invalid private WDM spin lock release", exited 1
and produced no passing receipt. This does not measure native CPU
interrupt priority, test watchdog expiry, or verify multi-CPU Windows
dispatch. The unmodified WinUSB comparison now stops before DriverEntry
at `ntoskrnl.exe!RtlUnregisterFeatureUsageProvider`.

[WDK acquisition contract](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/wdm/nf-wdm-keacquirespinlockraisetodpc)
[WDK spin-lock and dispatch-level rules](https://learn.microsoft.com/en-us/windows-hardware/drivers/kernel/preventing-errors-and-deadlocks-while-using-spin-locks)
[Clean installation and boots](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdmspin/compact.json)
[Native spin-lock checks and WinUSB refusal](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdmspin/spin-locks-winusb.json)
[Invalid release control](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdmspin/invalid-release.json)

### Private feature-use provider lifecycle

The local Windows 10.0.26100.9711 kernel exports register/unregister,
flush-arm and usage-record routines. The original WinUSB binary calls
register with a callback, descriptor and output handle, and uses that
handle for arm and unregister. Its callback handles reason 1. The
record call sites pass a buffer and a count of eight-byte records.

Commit f5ace18d implements a bounded invocation-local provider table.
Arming queues a callback, repeated arms coalesce, and unregister
delivers a pending callback before invalidating the handle. Callbacks
also run at private driver dispatch boundaries. Actual usage records
are aggregated by feature and reporting kind and emitted in the local
driver diagnostic stream. This scope leaves Windows feature configuration,
system-wide telemetry and asynchronous kernel flush timing open.

The clean stage13wdmfeat ISO installed and booted twice without media.
The WDM fixture required exact callback counts and distinct handles
after reuse. Twelve invocations each reported 31 from three submitted
values. The spin-lock regression also passed with zero retained app
pages. The extracted provider implementation passed quota, coalescing,
synchronous retirement, stale lookup, aggregation and teardown host
checks with the runtime calls substituted.

On the same ISO, the independent `--stale-feature-provider` control
armed a retired handle. The guest reported the invalid handle and
exited 1. The host exited 1 and left no passing receipt.

The original WinUSB SHA-256 matched the earlier comparisons.
It now rejects before DriverEntry at `ntoskrnl.exe!RtlNotifyFeatureUsage`.
The original driver still has no observed USB data transfer.

[Clean installation and boots](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdmfeat/compact.json)
[Native provider and original WinUSB comparison](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdmfeat/feature-provider-winusb.json)
[Guest usage output](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdmfeat/caller-output.txt)
[Retired provider refusal](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdmfeat/stale-provider.json)

### Private feature notifications

The local Windows kernel implementation and the original WinUSB call
site show an eight-byte notification with a 32-bit feature ID and two
16-bit reporting fields. The Windows routine copies the notification
before returning and reports a capacity error if its queue is full.
Commit f89a730e implements a bounded local FIFO and emits the complete
tuples to the driver diagnostic stream on teardown. The local queue
has no Windows system-wide subscription or WNF target delivery.

A temporary host DLL compiled the exact queue function with substituted
runtime calls. It accepted 64 seeded, randomly generated notifications
in order, rejected an overflow and a null pointer, and verified the
previous records after both refusals. The clean stage13wdmnote ISO
installed and booted twice without media. The guest emitted all 36
notifications in the expected order, including distinct IDs, kinds
and options after changing its caller buffer. The fixture also
required refusal of a null report and reran the separate provider
callback checks with zero retained app pages.

The original WinUSB SHA-256 matched the earlier comparisons. The
first unresolved import is now `ntoskrnl.exe!RtlRandomEx`, still before
DriverEntry. This test remains a startup diagnostic.

[Host queue controls](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdmnote/feature-notification-host.json)
[Clean installation and boots](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdmnote/compact.json)
[Native notification and WinUSB observations](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdmnote/feature-notification-winusb.json)

### Private seeded random generation

Commit a2f4aff3 implements the published seeded ULONG contract for
RtlRandomEx with the legacy seed recurrence. An extracted host test
compared 16,412 consecutive updates, including boundary seeds and
4,096 randomly seeded sequences, to Windows ntdll's caller seed
updates. Every Engacer result equaled its updated seed and stayed in
the documented range. The modern Windows kernel's locally inspected
export writes a generated value without using the incoming seed.
No exact return-sequence equivalence with this modern kernel build
is claimed. Stage13wdmrand installed and booted twice without its ISO.
The installed WDM fixture called RtlRandomEx with three different
starting seeds, including both ULONG extremes. It checked the
returned values, updated seeds and a subsequent call. Feature
notifications also passed with zero retained app pages.

The original WinUSB SHA-256 matched the earlier comparisons and now
stops before DriverEntry at `ntoskrnl.exe!IoBuildPartialMdl`. A partial
memory descriptor needs trusted source bounds and shared page
lifetime. DMA must remain under the native kernel with the owning
request and its cancellation/removal path.

[WDK RtlRandomEx contract](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/ntifs/nf-ntifs-rtlrandomex)
[Clean installation and boots](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdmrand/compact.json)
[Native seeded random and WinUSB observations](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdmrand/random-ex-winusb.json)

### Private memory descriptor page lifetime

Commit 1f0187ac adds a kernel pin for private, nonexecutable Windows
heap, virtual-allocation and pool pages. The pin makes committed
reservations resident and excludes unmapping and protection changes
that overlap the pinned pages. Shared mappings, thread stacks and
uncommitted reservations are outside the pin profile. A private MDL
holds the pin and a partial MDL retains its source, so freeing or
unlocking the source while a partial child exists is refused.

An extracted host check of the kernel pin helpers used a page-table
adapter to exercise demand commit, page-rounded ranges, overlapping
pin lifetime, stale-token refusal and refusal of inaccessible or
shared mappings. This is a gate test, not physical DMA evidence.

The clean stage13wdmmdl ISO installed and booted twice without media.
The fixture verified the bytes in a 200-byte partial view crossing a
page boundary, refusal of unmapping while pages were pinned, and
unlock/removal followed by normal pool release. The random-number
regression passed on the same installed image with zero retained app
pages. An independent `--invalid-partial-mdl` run on the same ISO used
an address one byte before the source. It explicitly refused the
subrange, exited 1 in the guest and host and left no passing receipt.

The original WinUSB SHA-256 matched the earlier comparisons and now
stops before DriverEntry at `ntoskrnl.exe!ExInterlockedInsertHeadList`.
This CPU view keeps physical page identifiers inside the kernel.
IRP-attached MDLs, DMA mapping and USB transfer cancellation remain
separate implementation requirements.

[WDK partial MDL contract](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/wdm/nf-wdm-iobuildpartialmdl)
[WDK page locking contract](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/wdm/nf-wdm-mmprobeandlockpages)
[Clean installation and boots](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdmmdl/compact.json)
[Native partial MDL and WinUSB observations](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdmmdl/partial-mdl-winusb.json)
[Out-of-range partial MDL refusal](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdmmdl/out-of-range-partial-mdl.json)

### Private interlocked list operations

Commit 08a26502 implements ExInterlockedInsertHeadList,
ExInterlockedInsertTailList and ExInterlockedRemoveHeadList over the
private scheduler spin lock. It validates the adjacent reciprocal
links before updating them. Insert returns the previous edge,
remove returns the removed first element, and an empty list returns
NULL. Native hardware interrupt exclusion remains the responsibility
of the physical host kernel.

A host DLL built from the production operations with a lock adapter
matched 8,192 seeded operations against a Python deque, including
returned entries, empty cases, reinsertion and both links of every
element after each operation. The clean stage13wdmlist ISO installed
and booted twice without media. The installed WDM fixture checked
both insertion return values, removal order, reciprocal pointers,
empty state and element reuse. The spin-lock regression also passed
with zero retained app pages.

On the same ISO, the independent `--invalid-list-links` run changed
a back-link immediately before removal. The guest reported
"Inconsistent private interlocked list links", exited 1, and left no
passing receipt. The original WinUSB SHA-256 matched the earlier
comparisons. It now stops before DriverEntry at
`ntoskrnl.exe!RtlQueryFeatureConfigurationChangeStamp`. No original
driver USB transfer has been observed.

[WDK doubly linked list contract](https://learn.microsoft.com/en-us/windows-hardware/drivers/kernel/singly-and-doubly-linked-lists)
[Clean installation and boots](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdmlist/compact.json)
[Native list checks and WinUSB observations](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdmlist/interlocked-list-winusb.json)
[Malformed list refusal](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdmlist/malformed-list.json)

### Reconcile the USB detach observer from audit Round 15

The original USB removal observer lost five relevant acceptance gates
under Python optimization. This finding was repaired in d3d3d61b but
was omitted from the first nine-row worklist. The old and current
source gates were extracted and run for valid and invalid baseline,
timeout, DMA reclaim, replacement DMA count and payload data at
optimization levels 0, 1 and 2. All 60 outcomes matched expectations.
The optimized old gates accepted each invalid condition. The current
gates rejected them at every level and retained the positive paths.

The archived positive BOT and UAS runs used independently generated
replacement bytes, and later runs verified retention across disk-only
restart. The fresh BOT rerun against the exact stage13wdmlist ISO
passed under Python optimization. It detached a device with an active
transfer, reclaimed seven DMA pages, and verified all 3,072 independently
generated replacement bytes before and after a disk-only boot. Both
backing-image hashes remained unchanged. This work concerns the native
xHCI storage path and its acceptance gates. It does not qualify WinUSB.

[USB observer controls](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/usb-detach-observer-reconciliation.json)
[Archived BOT result](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/usb-bot-independent-replacement.json)
[Archived UAS result](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/usb-uas-independent-replacement.json)
[Fresh BOT replacement and restart](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdmlist/usb-bot-readback.json)

### Reconcile the HDA observer from audit Round 31

Round 31 restored playback and outcome checks under optimization.
Its polarity oracle still accepted different amplitudes and a
one-sample alteration. Both false greens reproduced using the actual
old oracle at optimization level 2. Observer commit 3ab83bce requires
the complete frame-aligned PCM payload and generates an independent
seed when none is supplied. The corrected oracle accepted the exact
frames with and without surrounding silence. It rejected half
amplitude, one changed sample, inversion, truncation and unaligned
bytes.

On the clean stage13wdmlist ISO (08a26502), the optimized observer
with seed 1487319245 matched all 115,200 PCM bytes. The paired
`--without-controller` run on the same installed image returned
device error 1117 twice and left zero active DMA bytes. Both runs
used the previously verified installation. This closes the waveform
evidence defect for QEMU. Physical audio and reset recovery remain
open.

[Host amplitude and alignment controls](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdmlist/hda-pcm-oracle-controls.json)
[Native exact PCM](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdmlist/hda-exact-pcm.json)
[Native no-controller rejection](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdmlist/hda-no-controller.json)

### Reconcile the scheduler observer from audit Rounds 29 and 30

The original result assertion accepted missing success output under
Python optimization. Extracted controls reproduce that false green
at both optimization levels. The corrected observer accepts the
expected output and rejects a missing handoff result, unchanged
priority order, reversed order and extra dispatch records at all
three optimization levels.

A fresh disk-only QEMU run from the exact stage13wdmlist installation
completed 32 CPU-only handoffs per launch. Reversing the two fixture
thread priorities reversed the actual dispatch order. One repeated
process close retained zero pages. The fixture is a synthetic PE
executed in user mode. This establishes the tested scheduler effects
on this candidate.

[Observer controls](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdmlist/thread-observer-controls.json)
[Native scheduler result](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdmlist/thread-preemption.json)

### Reconcile the offline volume reader from audit Round 27

Observer repair 668c6bf9 moves disk integrity checks outside Python
assertions. Repeated the test using the stopped stage13wdmlist disk
after the BOT replacement and disk-only restart. The reader compiled
at optimization level 2 returned the expected SHA-256 for all 3,072
native payload bytes. The old optimized code returned a payload with
one flipped byte. The current reader rejected separate GPT header,
GPT entry array, both metadata bank headers, payload and read limit
controls. The read wrapper opened the source in binary read mode and
changed only bytes delivered to the observer.

[Original corruption evidence](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/offline-volume-corruption-optimized.json)
[Current disk reader controls](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdmlist/offline-volume-controls.json)

### Reconcile the release source gate from audit Round 146

The historical publisher helper accepted a forged loader hash under
optimization. Helper repair a56fff7f checks both the Git blob and the
working file explicitly. On the exact stage13wdmlist checkout, it
authenticated all 929 recorded inputs at optimization level 2. A
forged manifest digest, an empty manifest, a missing Git blob and an
injected divergent working-file digest all failed. The exact manifest
hash and source commit are in the receipt. This qualifies the source
integrity gate for that development build.

[Release source integrity controls](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdmlist/source-integrity-controls.json)

### Reconcile the System Monitor diagnostic from audit Round 10

The original diagnostic accepted the wrong contained CPU exception.
The archived before and after runs preserve that result and the
repair. On two fresh clones of the exact stage13wdmlist installation,
the normal diagnostic reported the expected exception vectors and
passed. The altered Calculator fixture generated exception vector
13. The kernel contained the app and System Monitor reported
isolation failure. The harness receipt records successful observation
of that expected rejection. This test covers the diagnostic paths
exercised in QEMU.

[Original wrong exception accepted](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/isolation-diagnostic-mutated-before.json)
[Current native diagnostic](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdmlist/isolation-diagnostic.json)
[Current wrong exception rejected](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdmlist/isolation-diagnostic-mutation.json)

### Scoped handoff disposition

The initial nine findings, the later executable diagnostic and input
receipt defects, and the supplemental observer reconciliations above
have recorded controls. The release tooling checks in broader audit
Rounds 2 and 3 have their own positive and negative results. Keep their
historical artifact scopes when reviewing the final candidate.

Continue the mandatory acceptance table with the first unresolved
original WinUSB import, RtlQueryFeatureConfigurationChangeStamp, and
verify the associated feature state and notification semantics before
counting native driver behavior. Untouched driver startup and useful
device transfer are separate acceptance observations. The wider audit
coverage table remains open, including other observers and platforms.

### App-private feature configuration snapshots

Commit 5a99b40d reads the owning app's HKCU Boot and Runtime binary
values at passive WDM dispatch boundaries. The snapshot stamp advances
only when the validated configuration changes. Missing entries return
STATUS_NOT_FOUND with the current stamp and preserve the output
configuration. Two independent scopes are kept for Boot and Runtime.

Installed QEMU tests on exact build 79cb074b04c25773ceb76464825dc143
added, updated and removed a seeded Runtime setting through the real
app-private registry. The driver read the exact payloads, observed
stable stamps for unchanged values and rejected malformed data.
The fresh ISO installed and started twice from disk. The unmodified
winusb.sys image still stops before DriverEntry. Its first unresolved
import advanced to ntoskrnl.exe!IoWMIRegistrationControl. This test
establishes private feature reads and stamp behavior. Original USB
data transfer remains pending.

[Windows read-only comparison](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13featureconfig/windows-reference-feature-query.json)
[Native configuration changes](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13featureconfig/feature-config-native.json)
[Original WinUSB retest](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13featureconfig/feature-config-winusb-after.json)

### Private WMI registration dispatch

Commit 9f15ae84 sends IRP_MN_REGINFO_EX to the admitted device's
driver dispatch and retains a validated private registration.
The installed QEMU probe checked ordinary registration, invalid
device and action rejection, a malformed reply, duplicate completion,
replacement and deregistration. Unsupported GUID updates are
reported explicitly. This is a private synchronous registration
route. It has no system-wide WMI provider service.

The exact development media installed and booted twice from disk.
The unmodified WinUSB loader moved to
ntoskrnl.exe!RtlUnregisterFeatureConfigurationChangeNotification
and still stopped before DriverEntry. No original USB transfer
was demonstrated.

[Native WMI registration and refusal controls](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wmi/wmi-registration-native.json)
[Original WinUSB retest](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wmi/wmi-winusb-after.json)

### Private feature configuration notifications

Commit a5d2c684 dispatches owned callbacks at passive WDM boundaries when
an app-private feature snapshot changes. The QEMU guest probe wrote a real
private registry value and verified the changed stamp and payload, one
callback delivery, removal of a second subscription and rejection of its
revoked handle. A host mutation that suppressed invocation failed the
callback assertion. The exact development media installed and booted
twice from disk. The original WinUSB driver stops before DriverEntry at
`ntoskrnl.exe!RtlGetVersion`. USB transfer remains pending.

[Installed QEMU baseline](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13fcnotify/fcnotify-baseline.json)
[Native notification control](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13fcnotify/fcnotify-native.json)
[Suppressed-callback mutation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13fcnotify/fcnotify-mutation.json)
[Original WinUSB retest](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13fcnotify/fcnotify-winusb-after.json)

### Private WDM compatibility version

Commit c316aba0 returns the existing Windows compatibility profile through
RtlGetVersion. It uses the same profile values as the Win32 version APIs.
The installed QEMU probe exercised both documented output layouts, rejected
an invalid size, and checked that fields beyond the declared layout were
preserved. The host control checked 2,636 combinations of buffer size,
access and execution level. The exact development media installed and
booted twice from disk. The original WinUSB driver stops before DriverEntry
at `ntoskrnl.exe!PoDirectedDripsSetDeviceFlags`. USB transfer remains pending.

[WDK contract](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/wdm/nf-wdm-rtlgetversion)
[Installed QEMU baseline](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13rtlv/qemu-installed.json)
[Native version control](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13rtlv/version-native.json)
[Host version control](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13rtlv/version-host.json)
[Original WinUSB retest](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13rtlv/original-winusb.json)

The read-only comparison of local x64 `ntoskrnl.exe` confirms that the
Set and Clear exports validate an associated device power record and a
six-bit mask, then update the record by setting or clearing the supplied
bits. In the reference `winusb.sys`, the call site obtains its device from
the framework and checks the returned NTSTATUS. Engacer's current USB
interface syscall exposes only an owned HID identity snapshot and session
lifetime. It has no matching device power record or directed idle path.
Both the WDF device association and backing USB power state therefore need
implementation before this call can report that it changed device policy.

Read-only comparison commands on Windows x64, with the installed
`ntoskrnl.exe` SHA-256
`4a6af9a3dbbeb440c4a9fbe8a4d6832eae751ac3a85860d860b8313a737a2e3a`:

```powershell
$kernel = "$env:SystemRoot/System32/ntoskrnl.exe"
llvm-readobj --file-headers --coff-exports $kernel
llvm-objdump -d --start-address=0x1404bd210 --stop-address=0x1404bd24b $kernel
llvm-objdump -d --start-address=0x1404fb540 --stop-address=0x1404fb57c $kernel
```

The addresses are specific to the stated binary. Export RVAs and image
base are available from the first command for other Windows builds.

### Native USB configuration for a vendor-specific interface

Commit 49b26ded retains a validated single vendor interface with one
alternate setting on the native xHCI controller. The device acknowledges
SET_CONFIGURATION and returns the selected configuration through
GET_CONFIGURATION before the kernel retains the slot. The controller
owns endpoint zero. This change does not arm data endpoints or grant app
access. Boot HID and native storage continue through their existing paths.

The preceding ISO rejected the same QEMU FTDI emulator after enumeration.
The candidate installed in QEMU and booted twice from disk. On the
installed system, the emulator configured successfully at boot and again
after removal and reconnection. QEMU's device-side trace captured both
configuration readbacks. An unrelated USB tablet was refused through a
hub. The first test only matched root-port refusal and timed out despite
that hub refusal. The repeated test checked both locations. The host
classifier control exercised 4,608 generated descriptor cases.

[Previous-build comparison](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13usbv/usb-vendor-before.json)
[Installed QEMU baseline](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13usbv/qemu-installed.json)
[Device-side and guest evidence](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13usbv/usb-vendor-native.json)
[Descriptor control](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13usbv/usb-vendor-host.json)

### Exclusive sessions for native vendor USB interfaces

Commit 25b0d7bf exposes configured vendor interfaces to the installed
Windows app through the private USB interface syscall. The device token
includes the process ID and USB attachment generation. A second process
cannot claim the live interface while its current installation owns it.
An expired installation no longer blocks admission. Removal invalidates
the device token and access through its existing session, including after
reattachment to the controller.

The exact candidate installed in QEMU and booted twice from disk. A native
x64 fixture used two concurrently admitted processes of the same installed
product. The child was refused while the parent held the interface, could
open it after close, and returned its claim on exit. The parent then held a
session through a real QEMU USB detach. The new attachment came with a
fresh token and the old session could no longer query it. A host control
modeled installation-generation revocation, and mutating out arbitration
caused the second-owner assertion to fail. This exercises private sessions
against the native USB controller. It does not initialize WinUSB or send
application data through it.

[Installed QEMU baseline](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13usbown/qemu-installed.json)
[Native session and reattachment evidence](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13usbown/ownership-native.json)
[Host session control](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13usbown/ownership-host.json)
[Disabled-arbitration mutation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13usbown/ownership-mutation.json)

### Native USB bulk data through the owned interface

Commit beff45b5 uses the endpoint descriptors to configure a full-speed or
high-speed bulk IN/OUT pair. The private session syscall validates the
attachment, direction, length and user buffer. The xHCI controller moves
the data through a kernel-owned DMA buffer. Failed transfers quarantine
the slot until normal controller removal so unresolved DMA is not reused.
The current operation is synchronous and limited to 1,024 bytes.

The exact candidate installed and booted twice from disk in QEMU. An
installed x64 probe wrote 29 seeded bytes and received 31 different bytes
from the independent QEMU device socket. The probe checked the short IN
length, preserved tail, invalid pipe, excessive size, invalid address and
closed-session refusal. The first run used a read-only buffer for the
invalid IN pipe test and hit the address guard. The second hit a socket
teardown race after payload validation. The final run isolated the pipe
check with writable memory and awaited the peer before shutting down QEMU.
A host mutation removing the copy back to the caller failed all 256 cases.

The reference winusb.sys still stops before DriverEntry at
`ntoskrnl.exe!PoDirectedDripsSetDeviceFlags`. Read-only inspection of the
same binary establishes a KMDF 1.15 bind record with 444 table slots.
The native bulk test does not execute that framework or the original driver.

[Installed QEMU baseline](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13usbbulk/qemu-installed.json)
[Native bidirectional payload](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13usbbulk/bulk-native.json)
[Suppressed copy mutation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13usbbulk/bulk-mutation.json)
[Original WinUSB retest](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13usbbulk/original-winusb.json)
[WinUSB bind record](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13usbbulk/winusb-wdf-bind-reference.json)
[WDF loader contract](https://github.com/microsoft/Windows-Driver-Frameworks/blob/main/src/framework/shared/inc/private/common/fxldr.h)

### Native root USB 2.0 link power transitions

Commit 987c689f stops the configured endpoint rings of an owned root-port
vendor interface before requesting xHCI U3. Resume observes the USB 2.0
signalling interval and checks the port's return to U0 before ringing the
endpoints. A bulk request also resumes the port before its transfer.
The private entry points reject calls without the matching live session.
This scope covers the native USB link, without claiming Windows DFx or
system-wide Modern Standby support.

The exact QEMU candidate installed and started twice from disk. An
independent QEMU MMIO read observed the device port register change from
0x663 (U3) to 0x603 (U0), first through explicit resume and a second time
when a bulk request woke the link. The independent socket peer verified
the bidirectional payload after resume. A host mutation forwarding the
unrelated PORTSC bits failed all 3,072 generated control cases.

The original winusb.sys still stops before DriverEntry at
`PoDirectedDripsSetDeviceFlags`. The reference call follows table slot 46
(WdfDeviceAssignS0IdleSettings) and uses the physical device from slot 33
(WdfDeviceWdmGetPhysicalDevice). Static inspection shows it supplies the
mask 0x2 in this build. The mask's DFx meaning and its WDF device policy
lifetime are separate from the verified native USB link transitions.

[Installed QEMU baseline](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13usbpm/qemu-installed.json)
[MMIO and socket evidence](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13usbpm/power-native.json)
[PORTSC mutation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13usbpm/power-port-mask.json)
[Original WinUSB retest](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13usbpm/original-winusb.json)
[KMDF 1.15 table](https://github.com/microsoft/Windows-Driver-Frameworks/blob/main/src/publicinc/wdf/kmdf/1.15/wdffuncenum.h)

### Private KMDF 1.15 driver and USB device lifecycle

Commit 443720d9 resolves WDFLDR bind and unbind by name and ordinal.
Its KMDF 1.15 function table provides driver creation, device creation,
and access to the assigned functional and physical WDM device objects.
The installed WDF probe checked rejection of a wrong table count and device
initialization handle, real AddDevice and request dispatch, then unload and
revocation of the table and globals. A scratch mutation suppressing
AddDevice failed the host test. The exact build installed and booted twice
from disk. The original WinUSB still stops before DriverEntry at
PoDirectedDripsSetDeviceFlags.

[Installed QEMU baseline](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13kmdf/qemu-installed.json)
[Native lifecycle](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13kmdf/kmdf-native.json)
[Mutation and validation controls](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13kmdf/kmdf-host.json)
[Original WinUSB retest](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13kmdf/original-winusb.json)

### KMDF S0 idle deadline backed by the native USB controller

Commit a0c11fa8 connects KMDF 1.15 slot 46 to a kernel timer for the
owned USB attachment. This profile supports a driver-managed timeout,
no remote wake, and a retained USB link. The timer belongs to the
session. Bulk completion rearms it, and closure or KMDF unload disarms
it. Unsupported policy settings are refused.

The exact QEMU build installed and booted twice from disk. An x64 WDF
probe assigned a 113 ms idle timeout, observed the link suspended after
the deadline, disabled the policy and checked that it remained awake.
Independent QEMU MMIO reads recorded PORTSC 0x663 and 0x603. Host controls
verified argument rejection, propagation of a disconnected session and
the unload request. This does not establish support for system-managed
idle policy, remote wake, or PoDirectedDripsSetDeviceFlags.

[Installed QEMU baseline](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfidle/qemu-installed.json)
[Slot 46 and controller-register evidence](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfidle/idle-native.json)
[Host policy controls](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfidle/idle-host.json)

### Directed power exclusion for the owned USB device

The Windows public PDB and the matching kernel executable identify the
DirectedDripsState.Flags consumer. Bit 1 skips the current device as a
directed-power candidate and leaves traversal of its children possible.
The reference WinUSB asks for that bit on its physical device. Commit
717da77e applies that exclusion to the owned USB root-port session. It
supports the observed bit, preserves normal S0 idle, and does not provide
machine-wide Modern Standby. MS-compatible Set and Clear are backed by
the actual directed link transition and reject unavailable flags.

The installed QEMU probe confirmed that the exclusion rejected a directed
transition, ordinary KMDF idle still reached U3, and clearing the flag
allowed a directed transition. QEMU independently read PORTSC 0x663 for
both accepted transitions and 0x603 after resume. Removing the exclusion
check in a scratch build failed the host test. The original winusb.sys
advanced to DbgPrintEx and still stopped before DriverEntry.

The first live image exceeded the 8 MiB installer boundary by 432 bytes.
Commit 63f0330c improves the existing lossless page encoding with a
bounded lookahead and keeps the original encodings as alternatives. The
actual C decoder recovered all 907 improved pages of the rejected pack
byte for byte. The accepted candidate's live image ends at 0x7fc1b0,
leaving 15,952 bytes below the unchanged firmware reservation. This exact
ISO installed in QEMU and booted twice from disk without the ISO.

[Windows symbol and comparison provenance](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13dripsp/drips-windows-reference.json)
[Native directed power and register evidence](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13dripsp/drips-native.json)
[Exclusion test mutation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13dripsp/drips-mutation.json)
[Lossless page verification and live limit](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13dripsp/pack-regression.json)
[Installed QEMU baseline](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13dripsp/qemu-installed.json)
[Original WinUSB retest](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13dripsp/original-winusb.json)

### Private DbgPrintEx output

Commit beb9a9b9 routes enabled driver diagnostics to the owning app's
output stream. It validates and bounds the data and handles the numeric,
pointer, and Unicode formats present in the reference WinUSB binary. It
uses the default error filter and caps each output at 512 bytes. The
installed test exercises calls at passive level. Userspace memory checks
are still restricted while a private driver holds a spin lock.

The exact QEMU build installed and booted twice from disk. A native x64
WDM probe checked variadic register and stack arguments, zero-padding,
counted Unicode, the default filter, invalid-pointer rejection, unsupported
format rejection and truncation. Both guest runs completed their assertions.
The first host runner failed while printing Unicode to a CP1252 console
and the rerun emitted ASCII-safe JSON. A host mutation forcing numeric
digits to zero was detected. The unmodified winusb.sys advanced to
WppRecorder.sys!imp_WppRecorderConfigure and still stops before DriverEntry.

[WDK contract](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/wdm/nf-wdm-dbgprintex)
[Installed QEMU baseline](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13dbg/qemu-installed.json)
[Native logging control](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13dbg/dbg-native.json)
[Host formatting and mutation control](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13dbg/dbg-host.json)
[Original WinUSB retest](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13dbg/original-winusb.json)

### Private WPP default recorder

Commits e50a5715 and f2b588a5 add a private bounded default WPP log.
The Windows recorder and WinUSB images distinguish a control block for
configure and replay from the opaque handle passed to the trace producer.
The implementation copies validated argument fields into a 16-entry ring
and writes replay records to app diagnostics at passive level. Replay
uses a session label and level filter. Global ETW session delivery remains
outside this implementation.

QEMU installed the candidate and started twice with the installer removed.
A compiled x64 WDM producer on the installed guest recorded 20 messages.
Replay returned exactly the last 16 in order with both original binary
fields. A too-low level, an invalid field, a disabled log and a closed
recorder produced no extra records. The host test also covered timestamp
rounding and stale producer handles, and its payload comparison detected
a one-bit mutation of the production capture code.

The unmodified WinUSB reached WDFLDR.SYS!WdfLdrQueryInterface in the import
resolver. It still stopped before DriverEntry and performed no USB I/O.

[Recorder configuration contract](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/wpprecorder/ns-wpprecorder-_recorder_configure_params)
[Windows ABI observations](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wpp/wpp-reference.json)
[Installed QEMU baseline](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wpp/qemu-installed.json)
[Native recorder test](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wpp/wpp-native.json)
[Host and mutation test](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wpp/wpp-host.json)
[Original WinUSB retest](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wpp/original-winusb.json)

### WDF loader driver-entry failure interface

Commit fdf2dece exposes the 24-byte driver-entry failure interface selected
by the Windows loader GUID. Its framework callback releases the owning
binding's provisional driver object. The loader rejects unrecognized GUIDs,
malformed interface headers, foreign globals and stale bindings.

The exact ISO installed and started twice from disk without the ISO. A
native x64 WDM fixture created a provisional WDF driver object, checked that
ordinary unbind rejected it while live, then called the queried failure
callback and successfully unbound. The caller observed the deliberate
initialization failure twice with its I/O buffer preserved. A host test
failed when the provisional handle release was removed.

The original WinUSB now stops at WDFLDR.SYS!WdfVersionUnbindClass before
DriverEntry. The reference image's class descriptor interval contains only
padding and requests no live class binding. This import result supplies no
evidence of original-driver initialization or USB I/O.

[Windows reference provenance](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfq/wdf-query-reference.json)
[Installed QEMU baseline](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfq/qemu-installed.json)
[Native failure and unbind](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfq/wdf-query-native.json)
[Host cleanup mutation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfq/wdf-query-host.json)
[Original WinUSB retest](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfq/original-winusb.json)
[Fixture source](https://github.com/enginsoysal/engacer-os/tree/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfq/repro)

### Private WDF class provider and client binding

Commit 265fc7d4 implements one class provider and one live binding for the
admitted private driver image. It initializes registered code, checks the
client name and version, calls the provider, validates the executable
function table, and rolls it back or revokes it on failure or teardown.
It cannot load a separate class-extension image or a global class provider.
The ordinal mappings use the actual WDFLDR exports of the reference Windows
image. Older scratch fixtures that used import hints as ordinals need
rebuilding with the correct exports.

The exact ISO installed and started twice without its media. A native x64
driver registered and called a real provider function, exercised missing
providers, mismatched versions, an invalid callback table and foreign
globals, then verified repeated unbind, table clearing and deinitialization.
The same assertions with the production code on the host rejected a
mutation that left detached function pointers in the client table.

The original WinUSB now maps and executes its PE entry point. The guest
recorded vector 13 at 0x11003f034. With the image mapped at 0x110020000,
this is WinUSB RVA 0x1f034, the compiler's fast-fail instruction in the
startup cookie check. The original-run harness failed because it expected
an unresolved import. WinUSB initialization and actual USB I/O remain open.

[Windows class ABI reference](https://doxygen.reactos.org/d1/d05/wdfldr_8h_source.html)
[Installed QEMU baseline](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfc/qemu-installed.json)
[Native class provider lifecycle](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfc/wdf-class-native.json)
[Host mutation test](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfc/wdf-class-host.json)
[Original WinUSB guest fault](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfc/original-winusb-serial.log)
[Fixture source](https://github.com/enginsoysal/engacer-os/tree/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfc/repro)

### Hardware-random PE stack cookies for private x64 drivers

Commit 700d29f6 initializes the relocated security-cookie slot described
by the PE32+ load configuration. The slot must be in a writable,
non-executable image section. The loader uses the existing hardware-random
source, treats the compiler sentinel and zero as invalid samples and
rejects initialization when entropy is unavailable.

The exact development ISO installed and started twice off disk without
the ISO. An x64 fixture built with compiler stack protection completed
requests against two independent mappings with distinct nondefault
cookies. On the explicit RDRAND-disabled QEMU profile, both mappings
were rejected with untouched result buffers. The host test also rejected
malformed metadata and detected the mutation that skipped the cookie write.

The original WinUSB image advanced past its PE startup cookie check.
With the app holding the USB session, the protected process returned the
ordinary status 0xc000000d and logged no process fault. Disassembly at
WinUSB RVA 0x114b3â€“0x114d6 shows the framework stub copies the counted
registry path and supplies the copy to WdfVersionBind, where the private
loader currently requires pointer equality. The original-run harness
does not yet instrument the binding rejection, so that diagnosis still
requires confirmation in the guest. No original USB transfer is proven.

[PE load configuration](https://learn.microsoft.com/en-us/windows/win32/api/winnt/ns-winnt-image_load_config_directory64)
[Installed QEMU baseline](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13cookie/qemu-installed.json)
[Native cookie tests](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13cookie/pe-cookie-native.json)
[Host bounds and mutation test](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13cookie/pe-cookie-host.json)
[Original WinUSB retest](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13cookie/winusb-entry.json)
[Compiler-protected test fixture](https://github.com/enginsoysal/engacer-os/tree/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13cookie/cookie-native)

### Ownership checks for copied WDF registry paths

Commit 0ab56f8e associates the app-private driver lifetime with a counted
service path derived from its image name. WDF bind, create and unbind and
WPP start check copied paths by length and contents within that lifetime.
The service path names the private driver identity and does not create a
service registration or open a registry handle.

The exact development ISO installed and started twice without its media.
An independent x64 WDF fixture bound, created its provisional driver object
and unbound using a separate copy of the path. A changed path and an invalid
buffer were rejected. The host test detected removal of the content check.

The unmodified WinUSB advanced through its PE entry point and framework
driver initialization. QEMU instruction tracing shows the original
EvtDriverDeviceAdd body ran and loaded function-table slot 55 at guest
0x11003917c (image RVA 0x1917c). That slot is
WdfDeviceInitSetPnpPowerEventCallbacks and remains unpopulated. The call
through the null slot caused the observed page fault at zero. The test
proves entry into AddDevice with an owned USB session. It does not prove a
created WDF device or original USB I/O.

[KMDF callback registration contract](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/wdfdevice/nf-wdfdevice-wdfdeviceinitsetpnppowereventcallbacks)
[Installed QEMU baseline](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfpath/qemu-installed.json)
[Native copied-path check](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfpath/wdf-path-native.json)
[Host content mutation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfpath/wdf-path-host.json)
[Original WinUSB retest](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfpath/winusb-entry.json)
[Original AddDevice instruction trace](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfpath/driver-execution.log)

### Owned USB PnP callback lifecycle

Commit 77f9421c adds KMDF slot 55 and runs callbacks across the private USB
device lifetime. It validates executable callback addresses, resumes the
kernel-owned USB session before starting, supplies distinct raw and
translated resource-list handles for the USB function, and unwinds the
phases that ran. Controller IRQs, MMIO and DMA remain owned by the kernel.
This implementation covers initial start and final teardown. It does not
cover planned query-stop, resource rebalance or callback delivery across
repeated idle transitions.

The exact development image installed and started twice off disk without
the ISO. An installed x64 driver with an owned USB session tested successful
start/dispatch/stop, failed hardware preparation, failed D0 entry and a
malformed callback. It read the actual active USB link state at callbacks.
The host test detected removal of the ReleaseHardware call.

The original WinUSB trace now returns from slot 55. The next indirect
call loads slot 71 at guest 0x1100391d8 (image RVA 0x191d8),
WdfDeviceInitSetFileObjectConfig. The unpopulated slot faults at zero.
Original device creation, file-object callbacks and USB transfers remain open.

[WDF callback ordering](https://learn.microsoft.com/en-us/windows-hardware/drivers/wdf/pnp-and-power-management-callback-sequences)
[Installed QEMU baseline](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13pnp/qemu-installed.json)
[Native PnP tests](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13pnp/pnp-native.json)
[Host cleanup mutation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13pnp/pnp-host.json)
[Original WinUSB instruction trace](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13pnp/driver-execution.log)

### Private WDF file object lifecycle

Commit 3d740bc3 adds registered file create, cleanup and close callbacks for
an admitted private USB device. The synchronous control entry constructs a
framework file object, accepts exactly one successful open completion
before dispatch, and revokes both handles at their lifecycle boundaries.
This is the single-control-request path. It does not expose a persistent
Windows file handle or support pending open completions.

The exact development ISO installed and started twice from disk without
the ISO. An installed x64 driver with an owned USB session exercised
open, dispatch, cleanup and close. The same driver checked explicit denial,
duplicate completion, invalid configuration and missing completion. The
host test checked other-thread access, stale handles and detected a
mutation that accepted duplicate completions.

The original WinUSB trace returns from WdfDeviceInitSetFileObjectConfig.
Its next indirect call loads slot 72 at guest 0x11003925d (image RVA
0x1925d), WdfDeviceInitSetRequestAttributes. That slot is unpopulated and
the original faults at zero before device creation or USB transfer.

[WDF file configuration](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/wdfdevice/ns-wdfdevice-_wdf_fileobject_config)
[KMDF 1.15 table](https://github.com/microsoft/Windows-Driver-Frameworks/blob/main/src/publicinc/wdf/kmdf/1.15/wdffuncenum.h)
[Installed QEMU baseline](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdffile/qemu-installed.json)
[Native file callbacks](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdffile/file-native.json)
[Host completion mutation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdffile/file-host.json)
[Original WinUSB instruction trace](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdffile/driver-execution.log)

### Typed private WDF device and request contexts

Commit 26007d5d implements the KMDF request attributes setter, typed object
storage for the private WDF device and synchronous file-open request,
and the exclusive-device setting. Each typed instance gets a distinct
zeroed allocation. Type information and callbacks are image-scoped.
Cleanup and destroy run before the corresponding allocation is released.

The exact development ISO installed and started twice off disk without
the ISO. An installed x64 fixture checked distinct 48-byte and 448-byte
contexts, wrong types and handles, failed open cleanup, rejection of
undersized overrides and the normal callback sequence through final
device release. The host test checked allocation failure, cross-thread
request scope, and detected a mutation that leaked the context.

The original WinUSB passes the request attributes and exclusive setters.
The trace advances to its FDO registry helper and the unpopulated slot
125, WdfFdoInitOpenRegistryKey, at guest 0x11003a924 (image RVA 0x1a924).
The call faults at zero before the device is created. Original USB I/O
has not yet occurred.

[Typed context ABI](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/wdfobject/ns-wdfobject-_wdf_object_context_type_info)
[Installed QEMU baseline](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfctx/qemu-installed.json)
[Native context lifecycle](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfctx/context-native.json)
[Host context leak mutation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfctx/context-host.json)
[Original WinUSB instruction trace](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfctx/driver-execution.log)

### App-private WDF hardware registry

Commit c0f5dbc7 connects WDF hardware-key open, DWORD query and close to
the existing app-private registry broker. The key path comes from the live
owned USB interface identity. A private instance key is provisioned on
its first open. WDF capabilities are read-only and closed on driver
teardown. Hardware-profile and software-key variants remain unsupported.

The exact development ISO installed and started twice off disk without
the ISO. An installed x64 caller wrote an exact DWORD and binary control
through Win32. The driver read the DWORD via both FDO and device WDF
paths, rejected the wrong type, a missing value, a closed handle and
write access. After reboot, the test ran from the existing key without
re-seeding the values. The host test detected accepting the binary value
as a DWORD.

The original WinUSB passes the hardware registry open/query/close
sequence, creates its private WDF device and writes to the typed context.
The execution trace then loads the unpopulated slot 13,
WdfCollectionCreate, at guest 0x11003947f (image RVA 0x1947f), and faults
at zero. AddDevice has not completed and original USB I/O remains open.

[WDF hardware registry contract](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/wdffdo/nf-wdffdo-wdffdoinitopenregistrykey)
[Installed QEMU baseline](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfreg/qemu-installed.json)
[Native persistence and negative tests](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfreg/registry-native.json)
[Host type-check mutation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfreg/registry-host.json)
[Original WinUSB instruction trace](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfreg/driver-execution.log)

### Private WDF collection and object ownership

Commits 8743e674, 0571432e and 3a8a6375 add scoped collection and object
handles, ordered membership, real reference retention and parent teardown.
The graph is bounded and rejects reference cycles. The implementation
only collects objects managed by its private object table. Device,
file and request handles still have separate lifetime implementations.
The first build hit the 1 MiB runtime link limit. On-demand allocation
of collection objects restored the original limit without raising it.

The exact development image installed and started twice from disk without
the ISO. An installed x64 fixture added duplicate references, removed
them individually, verified deferred destruction, rejected a cycle
and verified child cleanup. A host mutation that removed reference
retention failed the same lifetime assertion.

The original WinUSB passes WdfCollectionCreate. Its next fault is a
call through the unpopulated slot 204, WdfObjectContextGetObject, from
guest address 0x11003aaf2 (image RVA 0x1aaf2), in its device interface
registry helper. Original USB I/O remains unverified.

[Framework collection semantics](https://learn.microsoft.com/en-us/windows-hardware/drivers/wdf/framework-object-collections)
[Installed QEMU baseline](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfobj/qemu-installed.json)
[Native collection lifecycle](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfobj/collection-native.json)
[Host reference-retention mutation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfobj/collection-host.json)
[Original WinUSB instruction trace](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfobj/driver-execution.log)

### WDF context owner and persistent registry strings

Commits d5bb1379 and 69321546 resolve a context's live owning handle and
add WDF string objects backed by copied UTF-16 data. Registry reads
decode REG_SZ and REG_MULTI_SZ from the existing private store. They
preserve existing collection entries on a failed append or malformed
list. Standard object access maps to a private read capability without
granting write access.

The exact development image installed and started twice off disk without
the ISO. An installed x64 caller wrote real registry strings and the
driver decoded them on first run and again after reboot. The fixture
checked exact UTF-16 content, malformed-list rollback, wrong type,
stale handles and exact context-pointer reverse lookup. A host mutation
that left a partially decoded string appended failed.

The original WinUSB passes the context-owner lookup and registry string
calls. With no GUID strings provisioned for the fixture device, it
continues into the optional registry lookup and faults at unpopulated
slot 229, WdfRegistryOpenKey, at guest 0x11003b0b9 (image RVA 0x1b0b9).
No original USB transfer has been verified.

[WDF multi-string behavior](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/wdfregistry/nf-wdfregistry-wdfregistryquerymultistring)
[Installed QEMU baseline](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfstr/qemu-installed.json)
[Native registry strings and reboot](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfstr/string-native.json)
[Host rollback mutation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfstr/string-host.json)
[Original WinUSB instruction trace](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfstr/driver-execution.log)

### Existing relative registry subkeys

Development commit `2460f406` opens existing child keys through the
private parent registry capability. The exact QEMU image installed and
started twice without installer media. The installed x64 probe read a
child value before and after reboot and exercised access limits, absent
and absolute paths, traversal, and stale handles. The host mutation
that re-rooted the child lookup failed.

The original WinUSB continued past the optional registry lookup and
faulted when it called unpopulated slot 152, WdfIoQueueCreate. The
instruction trace shows the call through offset 0x4c0 at guest
0x110039d97. Original-driver USB transfers remain unverified.

[Installed QEMU baseline](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfkey/qemu-installed.json)
[Native subkey and reboot test](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfkey/subkey-native.json)
[Host parent-capability mutation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfkey/subkey-host.json)
[Original WinUSB instruction trace](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfkey/driver-execution.log)

### Buffered default queue controls

Development commit `a1f98361` installed in QEMU and started twice from
disk without installer media. The installed x64 probe submitted three
buffered controls before and after reboot. It checked the XOR result
from the actual queue callback, insufficient buffer size, duplicate
default-queue rejection, an explicit denied request and rejection of
duplicate completion. This path handles synchronous buffered device
controls through the private profile entry point.

The WPP recorder allocated its bounded ring during start and released
it during stop. The host test also exercised allocation failure and
detected changes to captured payloads. Native replay reproduced all
sixteen expected records on the same development image.

Original WinUSB called queue creation, received failure and entered its
cleanup path. Its first queue supplies both device-control and
internal-device-control callbacks, and the development runtime accepted
only the former. The cleanup path faulted at unpopulated slot 118,
WdfDriverWdmGetDriverObject, through offset 0x3b0 at guest 0x11003b356.
Original USB transfers remain unverified.

[Installed QEMU baseline](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfqueue/qemu-installed.json)
[Native queue controls](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfqueue/queue-native.json)
[Native WPP regression](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfqueue/wpp-native.json)
[Original WinUSB instruction trace](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfqueue/driver-execution.log)

### WDM driver-object identity

Development commit `71623066` installed in QEMU and started twice
without the ISO. Before and after reboot the installed x64 fixture
compared the pointer returned by WdfDriverWdmGetDriverObject with the
pointer passed to DriverEntry. Null, initializer and invalid globals
arguments returned no object.

The original WinUSB cleanup passes the repaired lookup without a
guest exception and exposes its earlier queue-create failure as
STATUS_NOT_SUPPORTED. Its device-control and internal-device-control
callback offsets are recorded with the executed failure branch.

[QEMU installation and boot](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfdrv/qemu-installed.json)
[Native driver identity](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfdrv/driverobj-native.json)
[Original WinUSB outcome](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfdrv/winusb-trace.json)
[Queue return analysis](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfdrv/queue-return-analysis.txt)

### Device-owned queue routing

Development commit `57e78215` installed in QEMU and started twice
without installer media. The installed x64 fixture forwarded a buffered
control to a second queue before and after reboot. The second queue
produced the exact expected bytes. The fixture rejected self-forwarding,
invalid queue handles and attempts to complete a forwarded request
from the first queue.

Original WinUSB proceeds past queue initialization and faults at
WdfUsbTargetDeviceCreateWithParameters, slot 421, with an eight-byte
configuration and client contract 0x602. The guest instruction at
0x11003c8af loads table offset 0xd28. Original-driver transfers are
still unverified.

[Installed QEMU baseline](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfroute/qemu-installed.json)
[Native queue forwarding](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfroute/routed-native.json)
[Original WinUSB instruction trace](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfroute/driver-execution.log)

### Native USB target and descriptors

Development commit `734e68cc` installed in QEMU and started twice
without installer media. The installed x64 probe read the FTDI identity
and complete configuration, including both bulk endpoint descriptors,
through the USB target before and after reboot. The fixture also checked
short buffers, invalid object types and deleted targets.

The original WinUSB passes USB target creation and both descriptor
calls, then faults at WdfUsbTargetDeviceSelectConfig. The trace shows
slot 330 through offset 0xa50 at guest 0x11003eac7, with a default
multi-interface configuration request. Original transfers remain open.

[Installed QEMU baseline](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfusb/qemu-installed.json)
[Native target and descriptors](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfusb/usbtarget-native.json)
[Original WinUSB instruction trace](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfusb/driver-execution.log)

### Native USB configuration and pipes

Development commit `af191033` installed in QEMU and started twice
without installer media. The installed x64 probe selected the existing
native configuration and compared both pipe handles with their endpoint
descriptors before and after reboot. Reselection retired the previous
interface and pipes, whereas an unsupported selection left them usable.

The unmodified WinUSB run hit the runtime pool guard. At guest
0x11002851f it passed a zero tag to the imported ExFreePoolWithTag and
the runtime terminated the process with a tag or lifetime diagnostic.
The reproduction script exited with an assertion because the run ended
before a normal NTSTATUS or a guest processor fault. USB transfer
acceptance remains open.

[Installed QEMU baseline](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfpipe/qemu-installed.json)
[Native interface and pipe handles](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfpipe/usbpipes-native.json)
[Original WinUSB instruction trace](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfpipe/driver-execution.log)
[Original WinUSB serial diagnostic](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfpipe/winusb-trace-serial.log)

### Private pool release and original pipe metadata

Development commit `d4b0835b` installed in QEMU and started twice
without installer media. The installed x64 probe dirtied two pages,
freed the allocation without an explicit tag, and observed zeros on
reuse before and after reboot. The host mapping adapter verified the
unmaps, wrong-tag and double-free rejection. Restoring the mandatory
tag check failed the positive zero-tag case.

WinUSB completes its default USB configuration and proceeds into
pipe initialization. It exits with STATUS_NOT_SUPPORTED instead of a
process fault. The trace shows that it zeroes its pipe-information
buffer and calls slot 341 at guest 0x110027f97. The development slot
required a preset Size even though the Microsoft implementation
writes the fields without reading Size. The earlier fixture had
preinitialized Size and missed this calling pattern.

[Installed QEMU baseline](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfpool/qemu-installed.json)
[Native pool release and reuse](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfpool/pool-native.json)
[Host guard and mutation test](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfpool/pool-host.json)
[Original WinUSB instruction trace](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfpool/driver-execution.log)
[Microsoft WDF pipe information implementation](https://github.com/microsoft/Windows-Driver-Frameworks/blob/main/src/framework/shared/targets/usb/fxusbpipe.cpp#L1771)

### Pipe information without an initialized Size

Development commit `0422cfb2` installed in QEMU and started twice
without installer media. The installed x64 probe completed reads
of both pipes into zero-initialized structures and verified that Size
stayed zero, before and after reboot.

Original WinUSB progressed through pipe interpretation and called
WdfMemoryCreate at slot 192 through offset 0x600. The indirect call
at guest 0x110028110 reached the absent slot and the private process
faulted. Original USB transfer qualification remains open.

[Installed QEMU baseline](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfinfo/qemu-installed.json)
[Native pipe information](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfinfo/pipeinfo-native.json)
[Original WinUSB instruction trace](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfinfo/driver-execution.log)

### WDF memory lifetime

Development commit `6939cbab` installed in QEMU and started twice
without installer media. The installed x64 driver checked the
length and contents of its allocation, invalid-parent rollback,
parent-driven cleanup, stale handles and zeroed reuse before and
after reboot.

The original WinUSB succeeded at WdfMemoryCreate and at the first
per-pipe queue creation. It returned STATUS_NOT_SUPPORTED after
creating the next queue with a stop callback. This is the slot 152
call at guest 0x11002827d, followed by the failure branch at
0x110028286. Original USB transfers remain unverified.

[Installed QEMU baseline](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfmem/qemu-installed.json)
[Native WDF memory](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfmem/memory-native.json)
[Original WinUSB instruction trace](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfmem/driver-execution.log)

### Queue stop on synchronous teardown

Development commit `8c079406` installed in QEMU and started twice
without installer media. The installed x64 probe forwarded a control
to a second queue and left it outstanding. The registered stop
callback received the purge action, was prevented from forwarding the
request and completed it as cancelled, before and after reboot.

Original WinUSB passed the per-pipe queue creation and faulted at
WdfRequestCreate, slot 247. The trace shows the call through offset
0x7b8 at guest 0x1100282e0. Original USB transfer qualification is open.

[Installed QEMU baseline](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfstop/qemu-installed.json)
[Native queue stop](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfstop/stop-native.json)
[Original WinUSB instruction trace](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfstop/driver-execution.log)

### Driver-created WDF requests

Development commit `588573d3` installed in QEMU and started twice
without installer media. The installed x64 probe created an untargeted
request and a pipe-targeted request, checked their independent WDM IRP
and stack storage, rejected an invalid target and verified deletion.

Original WinUSB passed WdfRequestCreate and then faulted at
WdfWorkItemCreate, slot 379. The trace shows table offset 0xbd8 at
guest 0x110028474. No original USB transfer has been verified.

[Installed QEMU baseline](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfreq/qemu-installed.json)
[Native WDF requests](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfreq/request-native.json)
[Original WinUSB instruction trace](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfreq/driver-execution.log)

### Work items on a private passive thread

Development commit `ae1195ca` installed in QEMU and started twice
without installer media. The installed x64 probe checked an actual
separate worker thread, deferred execution, coalescing of duplicate
enqueues, flush completion and parent identity before and after reboot.

Original WinUSB successfully created its work item for the first
pipe. The second pipe's queue then requested a resume callback as
well as a stop callback. The call at 0x1100283a7 enters slot 152 and
the branch at 0x1100283b2 handles its failure. The original process
returned STATUS_NOT_SUPPORTED. Original USB transfers remain open.

[Installed QEMU baseline](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfwork/qemu-installed.json)
[Native WDF worker](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfwork/work-native.json)
[Original WinUSB instruction trace](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfwork/driver-execution.log)

### Native USB link resume during a request

Development commit `d2486bda` installed in QEMU and started twice
without installer media. The initial fixture failed. The revised
fixture supplied the complete USB syscall argument set and logged the
observed link states. On the same installed image it saw U3 in the
stop callback, acknowledged the request, then saw U0 and completed it
from the resume callback, before and after reboot.

The original WinUSB succeeded at creating the second per-pipe queue
and returned STATUS_INSUFFICIENT_RESOURCES at the second work item
creation. The trace shows slot 379 at guest 0x11002847b and its failure
branch at 0x11002848a. Original bulk transfers remain open.

[Installed QEMU baseline](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfwake/qemu-installed.json)
[Initial fixture failure](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfwake/initial-fixture-failure-serial.log)
[Native xHCI link resume](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfwake/resume-native.json)
[Original WinUSB instruction trace](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfwake/driver-execution.log)

### Private WDF object quota

Development commit `f47e28fd` installed in QEMU and started twice
without installer media. The installed x64 probe allocated 32 WDF
objects, rejected the 33rd, then proved reclamation without reusing
a handle. It also repeated the USB link suspend/resume control.

Original WinUSB passes work item creation and the remaining per-pipe
setup. It faults at WdfUsbTargetDeviceRetrieveInformation, slot 323,
through table offset 0xa18 at guest 0x11003ca1c. Original USB
transfers remain open.

[Installed QEMU baseline](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfquota/qemu-installed.json)
[Native quota test](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfquota/quota-native.json)
[Original WinUSB instruction trace](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13wdfquota/driver-execution.log)

### Native USB device information

Development commit `12bb89ee` installed in QEMU and started twice
without installer media. The installed x64 probe compared WDF
device information against the device and configuration descriptors
and the native bulk profile. It also checked invalid sizes and object
types. These checks passed before and after reboot.

The original WinUSB passes the USB information call and reaches
WdfDeviceStopIdleActual, slot 438. The trace shows table offset 0xdb0
at guest 0x11003c020. Original bulk transfers remain unverified.

[Installed QEMU baseline](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13usbi/qemu-installed.json)
[Native USB information](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13usbi/usbinfo-native.json)
[Original WinUSB instruction trace](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13usbi/driver-execution.log)

### Native USB idle references

Development commit `8344158d` installed in QEMU and started twice
without installer media. The installed x64 probe held two idle
references. Releasing one kept the xHCI link in U0 beyond the idle
timeout. Releasing the last allowed U3. A subsequent hold woke the
link to U0, both before and after reboot.

Original WinUSB acquired the idle reference and faulted at
WdfIoTargetStart. The trace shows slot 171 through offset 0x558 at
guest 0x11003c1b9. Original bulk transfers remain open.

[Installed QEMU baseline](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13hold/qemu-installed.json)
[Native USB idle reference test](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13hold/idlehold-native.json)
[Original WinUSB instruction trace](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13hold/driver-execution.log)

### Native synchronous WDF bulk transfers

Development commit `31bfe60f` installed in QEMU and started twice
without installer media. The installed x64 test driver sent the
same verified seven-byte payload to an independent host socket peer
before and after reboot. The peer returned five bytes, which the
driver checked after the device's two FTDI status bytes. The probe
also checked stopped-target and wrong-direction rejections and the
default packet-size rule.

Original WinUSB passed WdfIoTargetStart during its hardware startup
and reached WdfDeviceGetIoTarget in the file-open path. The trace
shows slot 42 through offset 0x150 at guest 0x11003a717. The socket
evidence applies to the test driver. Original-driver transfers
remain unverified.

[Installed QEMU baseline](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13tio/qemu-installed.json)
[Native WDF bulk with independent socket peer](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13tio/targetio-native.json)
[Original WinUSB instruction trace](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13tio/driver-execution.log)

### Device-owned local I/O target

Development commit `481c6fc0` installed in QEMU and started twice
without installer media. The installed x64 probe checked the stable
local target handle, exact native PDO and independent stop/start
state. It repeated bidirectional USB bulk transfers with the socket
peer before and after reboot.

Original WinUSB passed local target lookup and reached
WdfIoQueuePurgeSynchronously while cleaning up the file object. The
trace shows slot 164 through offset 0x520 at guest 0x11003a091.
Original bulk transfer verification remains open.

[Installed QEMU baseline](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13local/qemu-installed.json)
[Native local target and bulk regression](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13local/localtarget-native.json)
[Original WinUSB instruction trace](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13local/driver-execution.log)

### Synchronous queue purge and restart

Development commit `12aa6aa1` installed in QEMU and started twice
without installer media. The installed x64 probe verified cancellation
of an already forwarded request and rejection of new requests to the
purged queue. Restart allowed forwarding again, and the independent
socket peer verified real USB traffic in both directions.

The original WinUSB passes synchronous queue purge and faults when it
calls WdfIoTargetPurge during device shutdown, slot 420. The trace
loads offset 0xd20 at guest 0x11003c462 and calls through it at
0x11003c4c4. Original USB transfers remain unverified.

[Installed QEMU baseline](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13purge/qemu-installed.json)
[Native queue purge, restart and bulk regression](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13purge/purge-native.json)
[Original WinUSB instruction trace](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13purge/driver-execution.log)

### Original WinUSB bulk I/O on QEMU

The installed `stage13copy` build from `8e25b26c` ran the original AMD64
Microsoft WinUSB driver from the local Windows installation. The FTDI
USB device was attached to QEMU xHCI. Its independent socket peer received
`b2 55 18 a3 00 01 17` and returned `64 0f c2 98 0b`. The app read those
five bytes after the two FTDI status bytes. Both calls reported seven
bytes and success. The sessionless interface query returned access denied.
The interface query within a session still returned no payload. This is
one diagnostic boot through the private driver-control API. Original
WinUSB DLL application entry points, repeated or varied traffic, error
paths, and other emulators and devices require separate qualification.
[Exact build and byte evidence](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13copy/winusb-trace.json)

The `stage13getqueue` run from `b575db62` exercised the original WinUSB
cancellation callback through `CancelSynchronousIo`. The pending read
completed with `STATUS_CANCELLED`, returned zero bytes and left its
sentinel unchanged. The next read returned the exact independent peer
payload on the same USB session. This cancellation happens before xHCI
submission. [Cancellation and recovery evidence](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13getqueue/winusb-trace.json)


### Original HID class loading and remaining I/O work

The earlier installed stage13hidkd QEMU run stopped before DriverEntry at
IoIncrementKeepAliveCount. A later installed stage13hidwpp run maps the
unmodified Microsoft HIDCLASS, WMILIB and HIDPARSE images and executes the
original HIDCLASS DriverEntry. The runtime instruction trace shows DriverEntry
returning success. The caller's historical `HIDCLASS_ENTRY_STATUS` label is
misleading: it records the later `EngacerDriverControlExW` result for an
arbitrary test IOCTL, which is `STATUS_NOT_SUPPORTED` because this path does
not create a HID PnP device or an IOCTL queue. It is not a failed DriverEntry
result and it is not HID report I/O evidence. See the [status correction](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13hidwpp/hidclass-status-correction.md)
and [original-driver trace](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13hidwpp/hidclass-trace.json).

The debugger status query reports that the private driver environment lacks
a Windows debugger transport. The keep-alive contract concerns the lifetime
of an owning application with a device file open. The WDF USB idle hold
controls a device power state and cannot establish the process-lifetime
contract.

[Original driver load](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13hidkd/original/hidclass-trace.json)
· [Debugger query](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13hidkd/fixture/wdm-debugger-trace.json)
· [IRP allocation](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13hidirp/fixture/wdm-irp-trace.json)
· [Persistent USB device properties](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13hidpset/fixture/wdm-device-property-trace.json)
· [Activity ID exchange](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13hidact/fixture/wdm-activity-trace.json)

HID profile acceptance remains open. It requires successful initialization
and report parsing, delivery to the owning client and resolution of queued
reads when the device is removed.

### WinUSB application entry points and controller cancellation

On the installed QEMU candidate from `3f76ce5a`, a diagnostic caller
claims a vendor interface and explicitly publishes its app-private driver
binding. It opens the returned link through CreateFileW. The original AMD64
winusb.dll, ucrtbase.dll and winusb.sys then initialize the handle, return the
18-byte device descriptor, and transfer exact bytes in both directions. The
QEMU USB serial peer captures the outbound bytes and supplies independent
inbound bytes. The DLL reports cancellation with Win32 error 995 after xHCI
has accepted and then retired the transfer. The cancelled read writes no
bytes, and a subsequent transfer succeeds on the same handle.

[Controller events](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13usbstat/serial-events.txt)
· [Original DLL and driver traces](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13usbstat/winusb-trace.json)
· [Independently varied payloads](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13qstate/varied/winusb-trace.json)

The MSI reinstall test removes and reinstalls the product at the same path,
then restarts the guest. The former handle is rejected by DeviceIoControl and
CloseHandle, its former link cannot be opened, and the original DLL reads the
descriptor with the newly issued handle.
[Reinstall and disk-only start evidence](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13usbstat/reinstall/generation.json)

Automatic device-interface discovery and binding for unmodified
third-party Windows callers are open. This evidence uses one virtual
vendor USB interface under QEMU. The final image, VMware, physical
hardware, remaining driver profiles, two-app arbitration and resource
qualification remain open.

Subsequent testing verified discovery by a Windows caller through
CfgMgr32 using app-scoped registration written by a reviewed MSI.
Standard INF installation and SetupAPI discovery remain open.
[WinUSB evidence](https://github.com/enginsoysal/engacer-os/tree/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13usbprop)

The private WDM power-setting callbacks observed actual VGA scanout
changes on the installed QEMU candidate. The fixture observed two
transitions and verified that an unsubscribed callback stayed inactive.
On the same image, original HIDCLASS image mapping still stopped before
DriverEntry on the unresolved ExUnsubscribeWnfStateChange import.
[HID candidate evidence](https://github.com/enginsoysal/engacer-os/tree/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/audit/stage13hidpow)
