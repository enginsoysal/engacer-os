# Engacer OS

**[Engacer OS X14 · Editing, extraction and file drag-and-drop](https://github.com/enginsoysal/engacer-os/releases/tag/x14-desktop-preview)** · [ISO](https://github.com/enginsoysal/engacer-os/releases/download/x14-desktop-preview/EngacerOS-M14LOCAL.iso) · [USB image](https://github.com/enginsoysal/engacer-os/releases/download/x14-desktop-preview/EngacerOS-M14LOCAL-usb.img) · [SHA-256](https://github.com/enginsoysal/engacer-os/releases/download/x14-desktop-preview/SHA256SUMS.txt)

Use a fresh disposable disk. X14 tests a Windows x64 text editor, archive extraction and dragging a file out of a window. See the report for the QEMU tests and their limits. Physical USB boot and general Windows compatibility are unverified. [X15 installer findings](docs/roadmap/x15.md) document why Firefox and Thunderbird stop before installation.

[Report and limits](docs/roadmap/x14.md) · [B01–B06 and X01–X18 roadmap](docs/roadmap/independent-os-x64.md) · [Exact build source](https://github.com/enginsoysal/engacer-os/tree/d88402feb989cf0fbcac873b95b41ecedbd9da47) · [Test evidence](https://github.com/enginsoysal/engacer-os/tree/x14-desktop-preview/evidence/x14)

An independent, MIT-licensed OS with its own loaders, kernel and desktop. Clear installation, customization and bounded CPU/RAM/storage use are core requirements. Windows applications are the first foreign ecosystem; Linux, macOS and ARM remain later extensions.


## Earlier releases and guides

**Earlier x64 release [2612.14.4](https://github.com/enginsoysal/engacer-os/releases/tag/2612.14.4).** QEMU verified the installation of the exact ISO, cancellation of a 500 MiB HTTPS download and a completed download with the expected SHA-256. See the [milestone](docs/milestones/2612-14-4.md) and [December plan](docs/milestones/2612-december.md).

**Earlier native release [M14.12 revision 3](https://github.com/enginsoysal/engacer-os/releases/tag/m1412-v0.14.12-r3).** The ISO passed installation and two disk-only starts in QEMU and VMware. Native x64 app bundles keep their own DLLs, registry and setup sources. The QEMU lifecycle test interrupted an update of app A and verified that a migrated app B still ran after the update, repair and removal of A.

- [Install the daily release in QEMU](docs/handbook/install-2612.md)
- [Install and manage Windows apps and dependencies](docs/handbook/windows-dependencies-m1412.md)
- [Release scope and limits](docs/releases/m1412-v0.14.12-r3.md)
- [Documentation and downloads](https://engaceros.brixcanvas.com/blog/downloads)

## Native qualification

[Native acceptance](evidence/M14/12/development/qemu-private-x86-candidate-boot.json), [interrupted two-app lifecycle](evidence/M14/12/development/qemu-private-x86-candidate-x64-lifecycle.json) and [independent public artifact readback](https://github.com/enginsoysal/engacer-os/blob/63f1a6f5719d4954269ba6ab63325d4d9b1c6a35/evidence/M14/12/development/public-r3-independent-identity-audit.json) record the tested build and scope. Physical USB boot and Secure Boot have no qualification for this release.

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
