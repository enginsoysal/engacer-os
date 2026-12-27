# Independent OS and Windows x86 and x64 roadmap

Owner direction, 16 December 2026. Preserve Engacer's own boot, kernel and native API. Keep application identity, user and installation generation under kernel ownership. Use shared versioned compatibility code with private app data, registry, DLL resolution and temporary storage. Keep shared documents explicit. Do not require another operating system inside the guest. Keep example packages optional and separate from the free base.

## Execution rules

Work in order. Budget at most four hours per iteration including documentation and checks. Split an oversized package into smaller verified outcomes. Record a failed check before changing the implementation. Do not move on with an unexplained failure. For media changes use one immutable ISO, independent observations and a broken control. Keep the release and test commits explicit. Count working scenarios by version rather than counting API names.

| ID | Deliverable and exit criterion |
|---|---|
| B01 | [Verified source baseline and reconciliation proposal](b01.md). Complete for the pinned snapshots. Integration is a separate review decision. |
| B02 | [MSI host verification](b02.md). Complete for two original packages, corrupt input, interrupted publication and DLL conflict controls. |
| B03 | [Local desktop build](b03.md). Complete on Windows x64 with an isolated Python environment and unchanged official release gates. |
| B04 | [Lumen distribution](b04.md). Complete for QEMU UEFI installation, two disk-only starts, profile defaults and Calendar persistence. Stock control rejected. |
| B05 | [Source and license review](b05.md). B03 and B04 source kits, notices, external inputs and rebuild comparisons. Keep the companion with each image. |
| B06 | [Automated build checks](b06.md). Host, source and profile checks rejected nine deliberate regressions before compilation. |
| X01 | [Three x64 command-line tasks](x01.md). Verified 7-Zip, SQLite and gofmt outputs after cold boot and with new inputs. Only 7-Zip used the guest installer. |
| X02 | [Open an MSI from Files](x02.md). Without a bundled installer or a preselected app, a double-click on the supplied Collector MSI opens one confirmation. Verified rejection, cancellation, installation and the service response after cold boot. |
| X03 | [Measured slot use, private page peaks and volume changes](x03.md). Verified address rejections, slot exhaustion and distinct storage failures. |
| X04 | 2612.16.3a. [Stock x64 client exchanged changing data with a separate TCP server](x04.md). One external Windows stream at a time. |
| X05 | 2612.16.3b. [Verified DNS, unknown names, refusal, cancellation and timeout in QEMU](x05.md). |
| X06 | 2612.16.3c. [Live HTTPS and three rejected certificate errors](x06.md) with an application-supplied CA. |
| X07 | [Storage prototype](x07.md) with 1,032 verified files and interrupted replacement on a fresh volume. |
| X08 | [Recovered an existing X06 volume after an interrupted migration](x08.md) using an independent raw VM disk. |
| X09 | 2612.16.4. [First-sequence MSI properties](x09.md) verified before costing. CMake reaches directory capacity. |
| X10 | [CMake 4.5.1 x64](x10.md). Passed fresh install, disk-only restart and independent MinGW Makefile and cache checks. |
| X11 | [Five independent x64 tasks](x11.md). Passed cancellation, output and resource checks with and without a private service. Four residual pages and a host CPU spike remain unexplained. |
| X12 | 2612.17â€“18. [Standalone MSI installations, explicit private components and stale selection tests](x12.md). |
| X13 | [Required DLL assistance, optional probes and cancellation](x13.md). |
| X14 | [Editor, archive and drag-and-drop tests](x14.md). |
| X15 | [Firefox and Thunderbird MSI inventories and first failure](x15.md). Both installations stopped at action 3074 on X14. |
| X16 | [Identify the embedded MSI executable architecture](x16.md). Execution remains unsupported. |
| X17 | [Conditional MSI planning and argument capture](x17.md). Execution remains disabled. |
| X18 | [Temporary MSI helper storage with explicit permission](x18.md). Execution remains disabled. |
| X19 | [Verified x64 installer helpers](x19.md). Limited to the documented type 1026 profile. |
| X20 | [PE32 mapping and inspection](x20.md). Execution remains outside this milestone. |
| X21 | [Native x86 helper startup](x21.md). Starts supported x86 helpers from a Windows x64 process with a private stack and thread environment. |
| X22 | [x86 file and memory calls](x22.md). Supports x86 helpers that allocate private memory and read and write files through Windows imports. |
| X23 | [x86 exception handling](x23.md). Checks the x86 thread context before resuming after a handled exception. |
| X24 | [x86 threads and local storage](x24.md). Runs x86 worker threads with separate local values, event signalling and timed waits. |
| X25 | [private x86 DLL dependencies](x25.md). Loads private x86 libraries beside the executable and releases dependencies after their final use. |
| X26 | [Standalone x86 console applications](x26.md). Runs an installed, unmodified 32-bit Windows console application on two data files before and after a cold boot. |
| X27 | [Mixed x86 and x64 process launches](x27.md). Starts x86 children from x64 parents and x64 children from x86 parents in the same installed application. |
| X28 | [Inherited pipes between x86 and x64 processes](x28.md). Transfers data through inherited pipes between 32-bit and 64-bit Windows processes. |
| X29 | [Private DLLs and shared documents across architectures](x29.md). Loads the app’s own x86 and x64 DLLs from separate system folders while sharing user documents. |
| X30 | [Private x86 and x64 registry views](x30.md). Keeps separate 32-bit and 64-bit machine registry values for each Windows application. |
| X31 | [Reviewed x86 setup with an x64 child](x31.md). Runs supported 32-bit Windows setup programs in a private installation area and can launch their installed x64 programs after reboot. |
| X32 | [Concurrent app isolation across x86 and x64](x32.md). Adds GetTempPathW for 32-bit programs and tests two running applications with matching DLL, registry and temporary file names. |
| X33 | [Updating and repairing an app alongside a running service](x33.md). Requires a successful commit for staged MSI updates and repairs and checks that another app’s service stays usable. |
| X34 | [Recovery after interrupted MSI installation](x34.md). Checks the saved transaction record again before publishing a Windows MSI installation. |
| X35 | [Installation generations and stale handles](x35.md). Checks the stored installation generation before admitting a replacement and tests access after a same-path reinstall. |
| X36–X45 | [Installer, x86 runtime, mixed applications and independent acceptance](x16-x45.md). |

Proposed distro commands are doctor, init, validate, build, test and package. Start on the tested Windows build host. A second host is a separate qualification. Retain existing hardware and WinUSB commitments separately. Win16 and DOS remain separate projects. Re-estimate after B04 and X01. This plan does not promise universal application compatibility.
