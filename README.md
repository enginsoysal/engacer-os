# Engacer OS

An independent, MIT-licensed OS with its own loaders, kernel and desktop. Clear installation, customization and bounded CPU/RAM/storage use are core requirements. Windows applications are the first foreign ecosystem; Linux, macOS and ARM remain later extensions.


## Download and get started

**[X10 desktop release](https://github.com/enginsoysal/engacer-os/releases/tag/x10-cmake-preview)** · [ISO](https://github.com/enginsoysal/engacer-os/releases/download/x10-cmake-preview/EngacerOS-M14LOCAL.iso) · [USB image](https://github.com/enginsoysal/engacer-os/releases/download/x10-cmake-preview/EngacerOS-M14LOCAL-usb.img) · [Report and limits](docs/roadmap/x10.md)

Use a fresh disposable disk. Layout 3 cannot mount layout 2. QEMU installed Kitware CMake 4.5.1 x64 and generated a MinGW Makefile and cache after a cold start using a separate test caller. Compilation and general Windows compatibility are unverified. Firefox MSI action 3074 remains unsupported. CMake and Make are separate inputs.

[X09 preview](https://github.com/enginsoysal/engacer-os/releases/tag/x09-first-sequence-preview) · [MSI property scheduling and file selection](docs/roadmap/x09.md). The original CMake MSI advances past type 307 and stops at the directory table. CMake installation remains open.

[X08 preview](https://github.com/enginsoysal/engacer-os/releases/tag/x08-migration-preview) · [Offline VM migration and recovery](docs/roadmap/x08.md). Keep backups. Stage a copy of a version 1 volume with a fresh X08 installation, then boot the separate output alone.

[X07 preview](https://github.com/enginsoysal/engacer-os/releases/tag/x07-volume-preview) · [Storage and interrupted writes](docs/roadmap/x07.md). Fresh disposable disks only. The new catalog has 1,536 slots shared by files and directories. Existing volumes require future migration work.

[X06 preview](https://github.com/enginsoysal/engacer-os/releases/tag/x06-https-preview) · [Windows x64 live HTTPS](docs/roadmap/x06.md). Google pprof fetched two changing profiles over TLS with an explicit application CA and rejected three certificate errors in QEMU.

[X05 preview](https://github.com/enginsoysal/engacer-os/releases/tag/x05-dns-preview) · [Windows x64 DNS and connection errors](docs/roadmap/x05.md). QEMU verified hostname resolution, an unknown name, refusal, cancellation and timeout on an isolated network.

[X04 preview](https://github.com/enginsoysal/engacer-os/releases/tag/x04-native-tcp-preview) · [Outbound Windows x64 TCP](docs/roadmap/x04.md). A stock client fetched changing data from a separate server and rejected a malformed response. One outbound Windows stream at a time.

[X03 preview](https://github.com/enginsoysal/engacer-os/releases/tag/x03-task-resources-preview) · [Windows x64 resource measurements](docs/roadmap/x03.md). QEMU recorded 64 above-range address requests while the Collector started. The next 4 MiB reservation succeeded within the supported window.

[X02 preview](https://github.com/enginsoysal/engacer-os/releases/tag/x02-generic-msi-preview) · [Double-click an MSI in Files](docs/roadmap/x02.md). No MSI is bundled. The QEMU test installs the separately supplied OpenTelemetry Collector x64 MSI and checks the service after a cold boot.

[X01 preview](https://github.com/enginsoysal/engacer-os/releases/tag/x01-x64-preview) · [Three x64 command-line tasks and limitations](docs/roadmap/x01.md). X01 reproduces the B06 ISO. Only 7-Zip was installed through Windows Apps. The test staged SQLite and gofmt separately.

[B06 desktop preview](https://github.com/enginsoysal/engacer-os/releases/tag/b06-desktop-preview) · [Check a build and reproduce the tests](docs/roadmap/b06.md). This separate preview exercises the build process. The regular desktop release remains 2612.16.2.

[Build the Lumen example distribution](docs/roadmap/b04.md) with its own setup, welcome file, appearance and initial app selection. [B04 preview media](https://github.com/enginsoysal/engacer-os/releases/tag/b04-lumen-preview) are separate from regular desktop releases. See the [component licenses and corresponding sources](docs/roadmap/b05.md) before redistributing either build.

[Build the desktop locally from a clean checkout](docs/roadmap/b03.md) with one build command after Windows toolchain setup. Local media use the M14LOCAL filename prefix after the OS name.

**Earlier desktop release [2612.16.2](https://github.com/enginsoysal/engacer-os/releases/tag/2612.16.2).** QEMU verified automatic service startup at the owner desktop, HTTP health after cold boot, shutdown and removal. [Evidence and limitations](docs/milestones/2612-16-2.md).

**Earlier daily x64 release [2612.06](https://github.com/enginsoysal/engacer-os/releases/tag/2612.06).** QEMU verified private HKCU DWORDs for two native x64 app identities after a cold boot. See the [milestone](docs/milestones/2612-06.md) and [December plan](docs/milestones/2612-december.md).

**Earlier native release [M14.12 revision 3](https://github.com/enginsoysal/engacer-os/releases/tag/m1412-v0.14.12-r3).** The ISO passed installation and two disk-only starts in QEMU and VMware. Native x64 app bundles keep their own DLLs, registry and setup sources. The QEMU lifecycle test interrupted an update of app A and verified that a migrated app B still ran after the update, repair and removal of A.

- [Install and restart in VMware](docs/handbook/install-m1410.md)
- [Install and manage Windows apps and dependencies](docs/handbook/windows-dependencies-m1412.md)
- [Release scope and limits](docs/releases/m1412-v0.14.12-r3.md)
- [Documentation and downloads](https://engaceros.brixcanvas.com/blog/downloads)

## Native qualification

[Native acceptance](evidence/M14/12/development/qemu-private-x86-candidate-boot.json), [interrupted two-app lifecycle](evidence/M14/12/development/qemu-private-x86-candidate-x64-lifecycle.json) and [independent public artifact readback](evidence/M14/12/development/public-r3-independent-identity-audit.json) record the tested build and scope. Physical USB boot and Secure Boot have no qualification for this release.

The [M14.12 milestone](docs/milestones/m14-12.md) tracks remaining work. See the [app environment architecture](docs/architecture/windows-app-environments.md) and [ordered M14 program](docs/milestones/m14-consolidated.md) for the broader Windows compatibility scope.

## Use, customize and contribute

| Task | Guide |
| --- | --- |
| Find instructions | [User handbook](docs/handbook/index.md) |
| Check capabilities and known limits | [Current status](docs/roadmap/status.md) |
| Build your own distribution | [Current recipe and historical editions](docs/handbook/distributions.md) |
| Understand the architecture | [Architecture overview](docs/architecture/overview.md) |
| Build or contribute | [Contributing](CONTRIBUTING.md), [pinned tools](tools/README.md) |
| Review project requirements | [Product principles](docs/architecture/product-principles.md) |

Optional applications have separate ownership: removing Calculator must not remove Files, Settings or the desktop. Custom distributions must validate their recipe and independently qualify their changed media. Core storage consent and protected ownership remain enforced.

## Release history and license

Earlier media, source tags and accepted evidence remain immutable. Follow the guide matching the version you download.

- [M14.2 accepted native runtime and public delivery](docs/releases/m142-v0.14.2.md)
- [M13.13 release and revised stability scope](docs/releases/m1313-v0.13.13.md)
- [M12.18 desktop release](docs/releases/m1218-v0.12.18.md)
- [M11.6 installation and matrix](docs/handbook/install-m116.md)
- [Ordered online project archive](https://engaceros.brixcanvas.com/blog/documentation-archive)

[MIT license](LICENSE). Third-party components retain their own licenses and provenance records. Source, documentation and release assets belong to [enginsoysal/engacer-os](https://github.com/enginsoysal/engacer-os).
